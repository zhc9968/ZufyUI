# ZufyUI API Reference

> This document covers the entire public API of the ZufyUI framework, **organized by usage category** (not by code/header order).
> Companion reading: [Project README & build](https://github.com/zhc9968/ZufyUI/blob/master/README.en.md).

> **How to read**: this is not just a signature list — each class first explains overall behavior, then each method's side effects, defaults and pitfalls. **You can use it correctly without reading the source.**

> **Two markers used throughout**:
> - **`Pitfall`**: real traps / counter-intuitive behavior — read these first.
> - **`Version`**: the release in which the API or its semantics changed notably (`added`/`changed`/`deprecated`). Current release is **v{{ZUFYUI_VERSION}}**.

###chapter: Colours and markers

- **Plain text** explains what the control/API is, its defaults and ordinary semantics. Read it first to build the mental model.
- **Green block · Recommended**: start here when you do not know how to write the first call; it gives the shortest correct setup, ownership model and configuration order.
- **Orange block · Warning**: check here when something does not apply, stalls, happens in the wrong order or breaks at a boundary; these are threading, lifetime, layout, clipping and animation contracts.
- **Red block · Error / Pitfall**: read before changing low-level paint or a provider; these cause crashes, UAF, races, out-of-bounds paint or broken interaction, not mere style preferences.
- **`Version`** only records significant API or semantic changes (added/changed/deprecated), not risk level.

###chapter: Namespaces and headers

- Everything is in `namespace ZufyUI`.
- Public compatibility headers live under `src/include/`: add that directory to the include path. See the standalone Engineering document for every folder responsibility, every `tools/` script and common commands.
- Since v2.2.0, real implementations live in `src/include/ZufyUI/{core,style,platform,drawing,controls,data,charts,services,professional,dsl}/`. Legacy aggregate headers only forward in dependency order; every existing `#include` remains compatible and the default is still header-only. `WindowAccessibility.inl` is included by `src/include/ZufyUI/core/Window.h` and is not a separate entry point.
- Compatibility header roles:
  - `ZufyUI.h`: core — types / signals / fonts / element base / layout / menus / window.
  - `ZufyUIAcrylic.h`: hand-written DComp composition effects + official acrylic/mica recipes (included by the core bootstrap layer).
  - `ZufyUIWidgets.h`: aggregate control-family entry (Label/Button/TextBox/TextEdit/ComboBox/…/ScrollViewer/TabView/icons).
  - `ZDataViewer.h`: data views (ListView/TableView/TreeView/DataGrid).
  - `ZufyUICharts.h`: **charts (BarChart/LineChart/PieChart)**.
  - `ZufyUIImages.h`: `Image` / `ImageManager` (image loading and device cache).
  - `ZufyUIIcons.h`: the `FontIcon` glyph control (the `Icon` enum itself lives in `ZufyUIWidgets.h`).
  - `ZufyUIWindowTool.h`: window extras (title bar / MessageBox / tray / system dialogs / theme bridge). Since v2.2.0 the UIA and debug-channel implementation belongs to core `WindowAccessibility.inl`, so Core no longer depends upward on this high-level header.
  - `ZufyUIHwndView.h`: native HWND host `HwndView` (WebView2 / camera / third-party / out-of-process windows).
  - `ZufyUIDragDrop.h`: drag & drop (included at the end of `ZufyUI.h`).
  - `ZufyUIInput.h`: `HitShape` geometry/alpha-mask hit testing and `InputLayers` routing.
  - `ZufyUIProfessional.h`: `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, docking, Ribbon, `DiagramCanvas` and the WebView host adapter on top of `DataGrid`.
  - `ZufyUIDraw.h`: imperative multi-layer `DrawSurface`; `ZufyUIVector.h`: compact normalized vector path `VectorGeometry`.
  - `ZufyUIDsl.h`: optional **fluent construction DSL** (purely additive; changes no existing control).
- All are **header-only**; `#pragma comment(lib, ...)` auto-links `d2d1 / dwrite / dwmapi / imm32 / winmm`.
- CMake targets are `ZufyUI::Core / Platform / Drawing / Controls / Data / Charts / Services / Professional / Dsl / All`; `Drawing` holds only low-level images/vectors while `Draw.h` belongs to `Controls` because of its dependencies. Optional C++20 named modules export `ZufyUI.Core / Widgets / Data / Professional` and are enabled through `tools/build_modules.ps1`, without changing the default header-only build.
- **Source encoding**: `.h` / `.cpp` files containing non-ASCII (e.g. Chinese) must be saved as **UTF-8 with BOM** (otherwise MSVC decodes them with the local code page and reports `C2143/C2259/C2888/C4819`); `.md` / `.tex` are saved as **UTF-8 without BOM**. For a BOM-free / ASCII-only copy, use `tools/export_ascii.py` (output `temp/ascii`, not committed).

###chapter: Units

- All coordinates and sizes are **DIP** (device-independent pixels), not physical pixels.
- The framework snaps to the physical pixel grid via `Snap()` before drawing; you do **not** do DPI math yourself.
- Mouse event coordinates are DIP too. Screen coordinates only appear in system APIs (`Create`, `ShowAt`, `FileDialog`).

###block_red_start
**Pitfall**

###block_red_end

###chapter: v2.6.0 companion layers and extension APIs (optional, zero core dependency)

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

###chapter: Object model & lifetime

- Controls are owned by `std::shared_ptr<T>`, created with `std::make_shared<T>()`.
- Mount to a parent via the container's `AddChild()`; the parent holds the child's `shared_ptr` — **the child survives as long as the parent**.
- Detached with no other `shared_ptr`, the element is destroyed; destruction auto-releases its offscreen cache and registered connections (internal `ConnectionGroup`).
- An element may have at most one parent at a time. Containers ignore null pointers, elements already attached to another parent/window, and mounts that would create a parent/descendant cycle; remove the old parent explicitly before moving a subtree.
- Single-content replacement validates the new subtree before swapping it in; a rejected replacement leaves the old content intact. Remove, clear, and container destruction all clear direct children's parent links, so detached subtrees can be mounted again.

###block_green_start
**Recommended ownership model**

Controls are owned by `std::shared_ptr`; the parent container holds children via `AddChild`. Use raw pointers or `weak_ptr` for cross-layer references; do not hold a parent's `shared_ptr` back, and do not let two containers own the same control.
###block_green_end

###block_red_start
**Pitfall**

- `UIElement::SetParent` stores a **raw** (non-owning) pointer; ownership always lives in the container/`Application` `shared_ptr`. An element records its window only as a **window id**, to avoid UAF if the window is destroyed first.
###block_red_end

###chapter: Signals & events

- Bind with `Connect(signal, slot)`, returns a `Connection`, auto-disconnected when the host element is destroyed.
- The slot may be any callable (lambda / function pointer / `std::function`).

###block_red_start
**Pitfall**

- do not connect a lambda that captures the host's own `shared_ptr` by value to the host's own signal — reference cycle, the whole subtree leaks. See the "Events & Signals" chapter.
###block_red_end

###chapter: Defaults

- Every control has `inline static` `Default*` fields (e.g. `Button::DefaultSize`).
- `static SetDefault*()` affects **only instances created afterwards**; instance setters affect only that instance.

###block_red_start
**Pitfall**

- static defaults are **process-global**; for different looks across windows, set before creating, or use per-instance setters.
###block_red_end

###chapter: Three cross-cutting concepts (all controls)

- **Enabled/disabled**: `UIElement::SetEnabled(false)` makes the element and subtree non-interactive (mouse/keyboard blocked); controls decide graying via `IsEffectivelyEnabled()`. **Disabled does not change layout** (still occupies space). `SetEnabled(false)` ≠ `SetVisible(false)`.
- **Focus**: an element can take keyboard focus only when it is mounted, its whole ancestor chain is visible, `IsEffectivelyEnabled()` is true, and `IsFocusable()` is true. Tab traversal moves focus; the focus ring shows only when focus comes from Tab, not mouse. Hiding or disabling a subtree immediately releases focus inside it, and focus requests for unavailable elements are rejected.
- **Offscreen cache**: see the "Element base" chapter. On by default; turn it off with `SetUseCache(false)` for frequently-animating / many-instance controls to save VRAM.

###chapter: Minimal program

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {   // Windows subsystem (/SUBSYSTEM:WINDOWS)
    Application app = Application::Instance();
    auto win = app.CreateWindow(900, 600, L"Hello ZufyUI");
    auto root = win->GetRootColumnBox();          // default root: ColumnBox, margin(20), spacing 10
    auto btn  = std::make_shared<Button>(L"Click me");
    btn->Connect(btn->Clicked, [] { /* ... */ });
    root->AddChild(btn);
    win->Show();                                  // Create does NOT auto-Show (since v1.8.0)
    return app.Run();
}
```

###block_red_start
**Pitfall**

- GUI apps use `wWinMain` + `/SUBSYSTEM:WINDOWS`. If you insist on `int main()`, set `/SUBSYSTEM:CONSOLE`, or add `#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")` — otherwise the linker won't find an entry point.
###block_red_end

###chapter: Event loop & threading

- `Application::Run()` runs the single message loop; **all windows/controls must be created and touched on the same UI thread**.
- To touch UI from a worker: use a signal's `ConnectionThread::UIThread`, or `detail::PostToUIThread`.

###chapter: Structure (outer → inner)

`Application` (process) → `Window` (top-level, optionally owned/modal) → root `Layout` (default `ColumnBox`) → containers (`Card`/`PageHost`/`TabView`/`ScrollViewer`/data views/…) → controls.
Overlays (menus/dropdowns/tooltips/system dialogs) use separate windows or a global overlay — not the root tree.

###chapter: Suggested reading path

1. This chapter + "Conventions" (DIP / shared_ptr / signals / defaults).
2. UI: "Layout" + "Element base" + "Basic controls".
3. Data UI: "Data views".
4. Charts: "Charts".
5. Window extras (title bar/tray/dialogs/accessibility/debug): the matching chapter.

###chapter: Color

```cpp
struct Color {
    float r, g, b, a;                 // components in [0,1], NOT 0..255
    Color(float r=0, float g=0, float b=0, float a=1.0f);
    static Color FromArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b);
    D2D1_COLOR_F ToD2D() const;
    static Color Lerp(const Color& c1, const Color& c2, float t);
};
```

###block_orange_start

###block_red_start
**Pitfall**

- components are floats in **[0,1]**; `Color(255,0,0)` is wrong (over-bright). For integer input use `Color::FromArgb(255,255,0,0)`.
###block_red_end

###chapter: Rect

```cpp
struct Rect {
    float x, y, width, height;
    Rect(float x=0, float y=0, float w=0, float h=0);
    bool Contains(float px, float py) const;   // half-open: x<=px<x+w
    D2D1_RECT_F ToD2D() const;
};
```
- `Contains` is **half-open [left,right)**; hit-testing relies on it.

###chapter: Thickness

```cpp
struct Thickness { float left, top, right, bottom; Thickness(float l=0,float t=0,float r=0,float b=0); };
```

###chapter: Size

```cpp
struct Size { float width, height; Size(float w=0, float h=0); };
```

###chapter: When to use signals

- Built-in `ZSignal` for control notifications (click, selection, value change).
- Custom controls: declare your own `ZSignal<...>` members and `Fire` them.

###chapter: ConnectionThread

```cpp
enum class ConnectionThread { CurrentThread, NewThread, UIThread };
```
- `CurrentThread` (default): slot runs synchronously on the firing thread.
- `NewThread`: **spawns a detached thread per Fire** — do not touch UI inside; a running slot cannot be cancelled midway; **not suitable for high-frequency signals** — use `UIThread` or your own pool instead. C++ exceptions from the slot are caught at the boundary and recorded in the error log instead of terminating the process.
- `UIThread`: posts the slot to the UI thread (the correct way to update UI from workers); queued tasks check liveness and skip after `disconnect` / receiver destruction. Both same-thread synchronous dispatch and `WM_UI_TASK` delivery have an exception boundary: slot failures are logged under `UIThread` and never cross `WndProc`.

###block_red_start
**Pitfall**

- `Fire` should run on the UI thread by default; firing from a worker with `CurrentThread` slots runs UI slots on that worker — that is a caller contract violation. For cross-thread firing, use `UIThread` slots or guarantee subscriber lifetime yourself.
- `NewThread` + a raw `this` capture + a receiver that may die early = UAF; use `ConnectWeak` to keep it alive, or `UIThread`.
###block_red_end

- **`Version`**: cross-thread/locking semantics hardened in `v1.15.0`; queued tasks gained liveness checks in `v1.24.0`.

###chapter: Connection (Qt-style passive handle)

```cpp
class Connection {
    void disconnect();
    bool isConnected() const;
    explicit operator bool() const;   // destructor does NOT auto-disconnect
};
```
- Disconnected by the receiver's `ConnectionGroup` on destruction; **`Connection`'s own destructor does not**.
- `disconnect()` logically invalidates pending `UIThread` / `NewThread` tasks, but **does not interrupt a slot already running**.

###block_red_start
**Pitfall**

- `Connection` is **not an RAII guard**; a temporary handle's destructor does not disconnect. Call `disconnect()` explicitly or rely on the receiver's group.
- it is safe to ignore the return of `connect`; calling `disconnect` after the signal is destroyed is safe (`alive` is atomic).
###block_red_end

- **`Version`**: passive-handle semantics since `v1.8.1`; the alive flag became atomic and pending tasks are cancelled since `v1.24.0`.

###chapter: ConnectionGroup

```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- Used internally by `UIElement` / `Window` to disconnect all connections they own.
- `size()` counts only live connections; manually disconnected connections are not counted.

###block_red_start
**Pitfall**

- `disconnectAll()` only removes connections; it does not invoke user slots.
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
    void Fire(TArgs... targs) const;
    void operator()(TArgs... targs) const;
};
```
- Fire with `Fire` (**there is no `emit` macro**).
- `ZSignal` is **not copyable or movable**; it is a member of controls/windows — never put it in a movable container.
- Signal arguments are passed to slots as **lvalues**; do not declare `T&&` slot parameters, and prefer `const T&` for large objects.

###block_red_start
**Pitfall**

- `Fire` iterates a **snapshot**, so a slot may safely `disconnect`; re-firing the same signal inside a slot goes through the "reentrant" path (local copy) — avoid deep recursion there.
- `Fire` concurrent with `ZSignal` destruction is UB; fire and destroy a signal on the same thread.
- A `CurrentThread` slot still runs synchronously on the caller's thread; its exception propagates out of `Fire` and later slots do not run. Do not rely on it to terminate the process outside the UI event loop.
- `NewThread` / `UIThread` are cross-thread boundaries: C++ exceptions are caught and sent to `RecordError()` (visible through debug command 13) without terminating the process. This does not catch structured exceptions such as access violations.
###block_red_end

- **`Version`**: `v1.18.0` adds a RAII guard so a throwing slot still restores reentrancy depth and releases the snapshot; non-movable since `v1.24.0`.

###chapter: Receiver context and ConnectWeak

- `elem->Connect(sig, slot)`, `Connect(elem, sig, slot)` and `sig.connect(elem, slot)` register the connection on `elem`'s `ConnectionGroup` and disconnect when `elem` is destroyed; `Window` supports the same.
- `ConnectWeak(self, sig, slot)` holds a weak reference; the slot's first parameter is `T*` or `T&`, keeps `self` alive during execution, and does nothing if the object is gone.
- Member-function pointers go through the free `Connect` / `ConnectWeak` only (compile-time type check); `elem->Connect(sig, &Class::Method)` is no longer supported.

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
**Pitfall**

- do not capture `self`'s `shared_ptr` by value inside a `ConnectWeak` slot — that creates a signal → slot → self → signal strong cycle.
###block_red_end

###chapter: Async tasks / RunAsync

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

- **v1.27.2 async:** `RunAsync<T>` runs on a worker, `AsyncCancelToken` cancels cooperatively, `AsyncProgress::Report` coalesces to the UI thread; completion/failure/cancel callbacks are delivered on the UI thread and dropped once `AsyncOwner` expires.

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

- ViewCore only abstracts scrolling, element recycling and request lifecycle; it does not define a universal data source. ListView already uses `ScrollAxis` for vertical scroll state.

###chapter: Global signals UIZSignals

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
- `RepaintRequest`/`LayoutInvalidated`/capture signals only fall back for **unmounted** elements; mounted ones route directly via `Window`.
- `DeviceReset`: release all caches keyed to the render target/device (e.g. `ImageDeviceCache`).
- `DrawOverlay` range-aware callbacks use `(Window*, ID2D1RenderTarget*, OverlayDrawScope&)`. The window first calls with `rt == nullptr` for a DamagePlan-only prepass, then calls with the real render target to draw; every call declares the current coverage. Built-in dropdown overlays use the same interface.

###block_red_start
**Pitfall**

- `DrawOverlay` carries a `Window*`; subscribers **must** filter by `GetWindow()` and call `DeclareNoDamage()` for unrelated windows. An omitted declaration, a range that does not cover the real drawing, or the legacy two-argument callback conservatively falls back to a full frame.
###block_red_end

- **`Version`**: `UIZSignals::Error` = `v1.16.0`; range-aware `OverlaySignal / OverlayDrawScope` and legacy two-argument full-frame fallback = `v2.5.0`.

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

###chapter: FontManager (singleton, text-layout cache)

```cpp
static FontManager& Instance();
IDWriteFactory* GetFactory();
IDWriteTextFormat* GetFormat(const FontSpec&);
bool SetAppFontCollection(IDWriteFontCollection*);   // install once, before formats
ComPtr<IDWriteTextLayout> GetRawLayout(text, fmt, maxW, maxH, noWrap);
ComPtr<IDWriteTextLayout> GetDisplayLayout(origText, fmt, maxW, maxH, noWrap);   // ellipsized
ComPtr<IDWriteTextLayout> GetStyledLayout(text, fmt, w, h, noWrap, hAlign, vAlign, lineSpacing, maxLines);
ComPtr<IDWriteTextLayout> GetStyledDisplayLayout(...);
void CacheDisplayLayout(...);  void CacheStyledDisplayLayout(...);
void SetGlobalFont(const FontSpec&);
ZSignal<> GlobalFontChanged;
```
- `SetAppFontCollection` must be called before any format/layout is created; it returns `false` when a cache or collection already exists. The manager holds a reference; menu paths that call `CreateTextFormat` directly still use system fonts.
- The layout cache is **bounded** (400 entries, FIFO evicts ¼) and returns strong refs (`ComPtr`), safe during use.

###block_red_start
**Pitfall**

- returned layouts are **shared read-only**; do not call `SetTextAlignment/SetLineSpacing/SetTrimming` on them (the cache key would no longer match).
- `GetFormat`'s `IDWriteTextFormat*` is **never evicted** — do not mutate it.
- the shared format returned by `GetFormat` sets `ParagraphAlignment` to `CENTER`. **Do not draw multi-line custom text with it directly**, or the text is vertically centred in a tall box and appears missing; use `GetStyledLayout(..., vAlign)` or your own format with `NEAR`.
###block_red_end

- **`Version`**: `GetStyledLayout`/global layout cache hardened in `v1.10.1`.

###chapter: Icon (font glyphs)

```cpp
enum class Icon : unsigned short { None=0x0000, Add=0xE710, Remove=0xE738, ..., Pin=0xE718, View=0xE890, ... };
inline const std::wstring& IconFontFamily();   // Segoe Fluent Icons → fallback Segoe MDL2 Assets
inline std::wstring IconGlyph(Icon);
```

###block_red_start
**Pitfall**

- the enum value **is the font codepoint**. Font fallback is probed **once, statically**; runtime font changes are not re-probed; a few Win11-only glyphs render as a box.
###block_red_end

- **`Version`**: `Icon` sunk into `ZufyUIWidgets.h` in `v1.13.0`; all `Label`-derived controls gained `SetIcon`.

###chapter: Layout properties

```cpp
virtual Size MeasureOverride(const Size& avail) = 0;
Size Measure(const Size& avail);   Size GetDesiredSize() const;
virtual void ArrangeOverride(const Rect&);   void Arrange(const Rect&);
Rect GetArrangedRect() const;
void InvalidateLayout();        // bubbles to root
void InvalidateLayoutSelf();    // self only (pool/virtual rebind), no bubble
void SetWidth/SetHeight(float);   float GetWidth/GetHeight() const;
void SetFillWidth/SetFillHeight(bool);   bool GetFillWidth/GetFillHeight() const;
void SetMargin(const Thickness&);
void SetMinWidth/SetMinHeight/SetMaxWidth/SetMaxHeight(float);
void SetMinSize/SetMaxSize(float,float);
void SetStretchWeights(float h, float v);
void SetHorizontalStretchWeight(float);   void SetVerticalStretchWeight(float);
virtual float GetDefaultHorizontalStretchWeight() const;   // and Vertical
```
- **Stretch weights**: containers (`ColumnBox`/`RowBox`/`GridLayout`) distribute **leftover** space by child weight. `FillWidth/Height` = "weight 1 on that axis". `GetDefault*` is the type default; `Set*` overrides it.

###block_red_start
**Pitfall**

- `SetWidth/SetHeight` is a **fixed size**; `SetFillWidth/Height` **fills the parent axis**; they compose with stretch weights.
- `MinWidth / MinHeight / MaxWidth / MaxHeight` clamp the final `DesiredSize` at the end of `Measure()`. Content-sized edges therefore reach the parent already constrained instead of relying on an `Arrange` correction.
- `GetDesiredSize()` is the result of the last `Measure`; may be stale right after changing content.
###block_red_end

- **`Version`**: `SetStretchWeights`/`GetDefault*` existed since the first release; **actual leftover distribution by explicit weights = `v1.17.0`**.

###chapter: Drawing / children / clipping / cache

```cpp
virtual void Draw(ID2D1RenderTarget* rt) = 0;
virtual void RefreshChildren();                              // update phase (UI thread)
virtual const std::vector<UIElement*>& GetChildren() const;  // render phase: pure read
virtual bool UseCache() const;   void SetUseCache(bool);     // default true
virtual std::optional<D2D1_RECT_F> GetClipRect() const;
void SetClipRect(const std::optional<Rect>&);
void SetBleed(float);
virtual void ReleaseDeviceResources();       // self only
void ReleaseDeviceResourcesRecursive();      // whole subtree
virtual D2D1::Matrix3x2F GetChildRenderTransform(UIElement* child) const;
```
- **Cache**: `UseCache()==true` renders into a per-element offscreen `ID2D1Bitmap1`; rebuilt only when `RequestRepaint()`-marked or size changes. Shadows add `bleed`.

###block_red_start
**Pitfall**

- controls whose content **changes every frame** (animation, live text, spinners) or with **many instances** (thousands) should `SetUseCache(false)`, or VRAM/rebuild cost explodes.
- `GetChildren()` must be pure-read at render time; `RefreshChildren()` must have run first (the window does this in `AdvanceFrame`).
- `ReleaseDeviceResources()` releases **self only**; use the recursive variant for subtrees.
- `SetVisible(false)` and `SetEnabled(false)` do more than stop drawing/hit testing: they also release keyboard focus held inside that subtree, so hidden pages and disabled controls cannot keep receiving input.
###block_red_end

- **`Version`**: `ReleaseDeviceResourcesRecursive()` = `v1.18.0`; `SetUseCache(false)` now immediately frees an existing bitmap.

###chapter: Visibility / enabled / tooltip / cursor

```cpp
void SetVisible(bool);  void SetVisibleNoInvalidate(bool);  bool IsVisible() const;
void SetEnabled(bool);  bool IsEnabled() const;  bool IsEffectivelyEnabled() const;
void SetToolTip(const std::wstring&);   virtual std::wstring GetToolTip() const;
void SetCursor(HCURSOR);   HCURSOR GetDesiredCursor() const;
void SetPointerCursors(HCURSOR normal, HCURSOR pressed, HCURSOR disabled);
HCURSOR GetPointerCursor(bool pressed) const;  virtual HCURSOR GetPointerCursorAt(float x, float y, bool pressed) const;
virtual void OnPointerCancel();   // capture stolen/system cancel
```
- Disabled elements are excluded from hit-test/hover. Tooltips **walk up** to parents.

###block_red_start
**Pitfall**

- `SetCursor` does not call `::SetCursor` directly; it defers to `WM_SETCURSOR` to avoid flicker.
###block_red_end

###chapter: Context menu / drag regions / layout participation

```cpp
void SetContextMenu(std::shared_ptr<Menu>);
void SetContextMenuFactory(std::function<std::shared_ptr<Menu>()>);
std::shared_ptr<Menu> BuildContextMenu() const;
enum class LayoutParticipation { Normal, DrawBeforeLayout, DrawAfterLayout };
void SetLayoutParticipation(LayoutParticipation);
void SetDraggable(bool);  void SetDragRegion(const Rect&);  void ClearDragRegion();
virtual int NonClientHitTest(float x, float y) const;
```

###block_red_start
**Pitfall**

- `DrawBeforeLayout`/`DrawAfterLayout` are drawn by separate channels — do **not** also place them in the root tree (double draw). The custom title bar is `DrawBeforeLayout` and manages its own position.
###block_red_end

###chapter: Event virtuals & element signals

```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual bool HoverPaintRequiresProvider() const;
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
void TickAnimation(float dt);  bool IsAnimationTickEligible() const;
virtual bool OnMouseWheel(float dx, float dy);
virtual bool OnMouseWheelAt(float x, float y, float dx, float dy);   // defaults to old virtual
virtual bool IsTextInput() const;  virtual bool AcceptsTab() const;  virtual bool IsFocusable() const;
virtual Rect GetImeCandidateRect() const;  virtual void SetCompositionText(...);
// element signals
ZSignal<> MouseEnter, MouseLeave, Focused, Blurred;
ZSignal<float,float> MouseMove, MouseDown, MouseUp;
ZSignal<WPARAM,LPARAM> KeyDown, KeyUp;   ZSignal<wchar_t> Char;
```
- The window prefers `OnMouseWheelAt`, passing the current DIP position; its default implementation forwards to the legacy `OnMouseWheel`. Scroll containers use it to force the bar's axis and return false at the limit so the wheel bubbles.
- `Label`, `Layout`, `LayoutHost`, `PageHost` and `ScrollViewer` have no default root-level hover appearance and override `HoverPaintRequiresProvider()`. The base implementation calls `RequestRepaint()` only when an explicit window/application `StyleProvider` may customize root hover. A custom passive subclass whose `Draw()` depends on `DebugHovered()` should override `OnMouseEnter/Leave` and register its real range; controls with intrinsic hover visuals or animations keep their own callbacks.
- Containers forwarding animation to children must call `TickAnimation(dt)`. The window excludes subtrees clipped by an ancestor or scrolled outside the viewport from both ticking and the active set for that frame. Without a window frame context it is equivalent to `UpdateAnimation(dt)`.

###block_red_start
**Pitfall**

- animated controls must make `HasActiveAnimation()` correct, or the frame loop stops and the animation freezes.
- when aggregating children in `HasActiveAnimation()`, check `IsAnimationTickEligible()`; do not let an offscreen child's active state keep a parent container alive.
- a multi-line editor must return true from `AcceptsTab()` to consume Tab for indent; otherwise Tab moves focus.
###block_red_end

- **`Version`**: `AcceptsTab()` = `v1.18.0`; `TickAnimation` / `IsAnimationTickEligible` = `v2.3.2`; `HoverPaintRequiresProvider()` and conditional root-hover repaint for passive transparent surfaces = `v2.5.1`.

###chapter: Accessibility (UIA) — v1.17.0


###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- UIA callbacks may enter from COM/RPC threads; protect provider/context/element caches and detach before window release.
###block_orange_end

```cpp
void SetAccessibleName(const std::wstring&);  std::wstring GetAccessibleName() const;
void SetAccessibleDescription(const std::wstring&);
void SetAutomationId(const std::wstring&);     std::wstring GetAutomationIdOrAuto() const;   // auto e{n}
void SetAccessibleRole(AccessibleRole);  virtual AccessibleRole GetAccessibleRole() const;
virtual std::wstring DefaultAccessibleName() const;  virtual bool IsAccessibilityIgnored() const;
std::vector<UIElement*> GetAccessibleChildren() const;
// Pattern virtuals (dispatched by role)
virtual void AccessibilityInvoke();
virtual std::wstring GetAccessibleValue() const;  virtual void SetAccessibleValue(const std::wstring&);
virtual bool IsAccessibleReadOnly() const;
virtual int  GetAccessibleToggleState() const;   virtual void AccessibilityToggle();
virtual int  GetAccessibleExpandState() const;   virtual void AccessibilityExpand/Collapse();
virtual double GetAccessibleRangeValue() const;  virtual void SetAccessibleRangeValue(double);
virtual double GetAccessibleRangeMin/Max/Step() const;
void AccessibilityNotifyFocus/PropertyChanged/StructureChanged();
```

###block_red_start
**Pitfall**

- the role decides which UIA Patterns are exposed (Button/MenuItem→Invoke; Edit/Document→Value; Slider/ProgressBar→RangeValue; toggle state ≥0→Toggle; expand state ≥0→ExpandCollapse). Hidden nodes are not exposed by default.
- UIA actions first verify that the element is still in a window, its whole ancestor chain is visible, and it is effectively enabled. An unavailable element returns `UIA_E_ELEMENTNOTAVAILABLE`, a disabled one returns `UIA_E_ELEMENTNOTENABLED`, and hidden targets, read-only writes, or elements without the corresponding Toggle/Expand/Collapse state return `UIA_E_INVALIDOPERATION`; a request for the already-current expand state succeeds idempotently. RangeValue must be finite and inside the control's range or the call returns `E_INVALIDARG`.
###block_red_end

- **`Version`**: UIA provider since `v1.17.0`. `v1.26.0` synchronizes the provider cache/context lifetime with COM callback threads, preventing UIA from invoking a released provider.

###chapter: Fonts (element-level)

```cpp
static void SetGlobalFont(const FontSpec&);  void SetFont(const FontSpec&);
void SetFontFamily/SetFontSize/SetFontWeight(...);  void ClearFont();
virtual std::optional<FontSpec> GetTypeDefaultFont() const;  FontSpec GetEffectiveFontSpec() const;
```
- Resolution chain: **instance override → type default → global**.

###block_red_start
**Pitfall**

- writing `fontOverride_` (contains `std::wstring`) must be serialized with rendering; `StoreFontOverride`/`InvalidateFontCache` take `renderLock_` for mounted elements.
###block_red_end

###chapter: Shadow


###block_green_start
**Recommended**

- The default paints only an outer shadow; opt into outer+inner or full filled shadow explicitly.
###block_green_end

###block_orange_start
**Warning**

- Align shadows to the element's real arranged bounds; never silently lower shadow quality or layers for uncached Cards.
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- Uncached elements draw shadows directly in the normal composition pass; explicitly cached elements bake the shadow into their bitmap. `Card` is uncached by default.
- `Filled` keeps the legacy cumulative fill; `Outer` cuts out the object silhouette and keeps only the outer halo; `OuterInner` adds an inward-fading edge shadow. All elements default to `Outer`; other modes are opt-in.
- `Card` draws its own shadow from the resolved Provider corner radius and inset visible background bounds; the Window no longer draws Card shadows, preventing misalignment.

###chapter: Debug counters (per element)

`DebugMeasureCount/ArrangeCount/RepaintCount/DrawCount/CacheValid/CacheBytes/MeasureMs/ArrangeMs/DrawMs/AnimationProgress/ResetCounters`, etc. — **`Version`**: `v1.17.0`, used by the debug channel Top-N.

###chapter: Layout (base)


###block_green_start
**Recommended**

- Subclasses implement only `MeasureOverride` / `ArrangeOverride`; use DIP sizes and honour the parent's measure contract.
###block_green_end

###block_orange_start
**Warning**

- Never measure children again from `ArrangeOverride`; leave compressed remeasure to the base `Arrange` wrapper.
###block_orange_end

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- Layout containers **never cache**.

###chapter: ColumnBox (vertical) / RowBox (horizontal)


###block_green_start
**Recommended**

- Use `SetFillWidth(true)` to occupy parent width and explicit sizes for fixed geometry; do not guess from stretch weights.
###block_green_end

###block_orange_start
**Warning**

- `RowBox` measures natural width by default; long text can widen an outer horizontal scroller unless children are constrained first.
###block_orange_end

```cpp
enum class LayoutAlignment { Start, Center, End, Stretch };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
ColumnBox(); RowBox();
void AddChild(std::shared_ptr<UIElement>);  void ClearChildren();
void RemoveChild(std::shared_ptr<UIElement>);  void RemoveChildAt(int);  void InsertChild(int, std::shared_ptr<UIElement>);
void SetSpacing(float);
void SetJustify(Justify);              // main axis: Start/Center/End/SpaceBetween/SpaceAround
void SetCrossAlign(LayoutAlignment);   // cross axis; Stretch is the compatibility default
void SetFitToAvailable(bool);          // RowBox: proportionally fit a constrained parent; default false
```
- `ColumnBox` fills width, no vertical stretch; `RowBox` the opposite.
- `Justify` distributes leftover only when no child is flex/stretching; `CrossAlign` set to Center/Start/End uses the child's desiredSize instead of forcing a fill.
- `RowBox::SetFitToAvailable(true)` shrinks children proportionally inside a finite parent, preventing ordinary form rows from widening the page; keep it `false` for rows designed to scroll horizontally.

###block_red_start
**Pitfall**

- `AddChild` calls `SetParent(this)`; the container owns via `shared_ptr`. A child still owned by another parent or window must be removed first, and cyclic mounts are rejected. If a child sets an explicit `SetHeight`, leftover space is **added on top** by weight.
###block_red_end

- **`Version`**: leftover distribution by child stretch weight since `v1.17.0`.

###chapter: GridLayout


###block_green_start
**Recommended**

- Create tracks with `SetColumnCount/SetRowCount` or stretch setters, then place each child in an explicit cell.
###block_green_end

###block_red_start
**Error**

- Do not add Label/ColumnBox spacers to create missing tracks; empty tracks exist and fake spacers break spacing and hit testing.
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
- Row/column counts come from `SetColumnCount/SetRowCount` (or `SetColumnStretch/SetRowStretch`); **empty tracks still exist**, so no placeholder children are needed.
- `SetCellAlignment` controls how a child sits inside its own cell (default `Stretch`); `SetHorizontalAlignment/SetVerticalAlignment` align the whole grid content in the leftover space.
- A 1×1 grid can also use content alignment; `SetColumnStretch(2, ...)` creates a third column.
- Without explicit row/col stretch, the cell weight is the **max** of spanned children's weights.
- **`Version`**: since `v1.26.0`, an explicit `SetWidth/SetHeight` on the Grid is also used as the cell measurement scope; it no longer reports 260 while arranging rows at 274+.

###chapter: LayoutHost / Card / Page


###block_green_start
**Recommended**

- Use `Page::SetScrollableContent` for page scrolling; Card caching is off and shadow mode is explicitly selected.
###block_green_end

###block_orange_start
**Warning**

- Caches are per control, never a flattened page bitmap; mark content/state changes with `RequestRepaint`.
###block_orange_end

```cpp
class LayoutHost : public UIElement {
    std::shared_ptr<UIElement> GetLayout() const;  void SetLayout(...);
    std::shared_ptr<UIElement> GetContent() const; void SetContent(...);   // single-content alias
    void SetContentAlignment(LayoutAlignment h, LayoutAlignment v);        // default Stretch
};
class Card : public LayoutHost { DefaultPadding=12; DefaultCornerRadius=8; ... };
void SetHoverAnimationEnabled(bool);   bool IsHoverAnimationEnabled() const;   // default false
void SetClickEnabled(bool);   bool IsClickEnabled() const;   ZSignal<> Clicked;   // whole-card click
void SetPressedBackgroundColor(Color);
void SetPressAnimationSpeed(float);
void SetContent(const std::wstring& title, const std::wstring& description, std::shared_ptr<UIElement> action=nullptr);
class Page : public LayoutHost { DefaultPadding=10; ... };
void Page::SetScrollableContent(std::shared_ptr<UIElement> content);   // one line: wrap in ScrollViewer(fill)+8px
```
- `LayoutHost` is a single-content host; `Card` is a rounded/bordered static card with no hover animation by default; opt in with `SetHoverAnimationEnabled(true)` or by setting hover colors/speed. `Page` is the page container for `TabView`/`PageHost`.
- `LayoutHost::SetLayout` / `SetContent` and the single/multi-content replacement APIs of `PageHost`, `TabView`, `SplitView`, `Drawer`, `Expander`, etc. follow the same ownership rule: an invalid or cyclic subtree never replaces the current content, so the old subtree remains valid on failure.
- `SetClickEnabled(true)` makes the whole card a click target (hand cursor, Hover, Pressed, `Clicked`); defaults use theme `ControlHover` / `ControlPressed`, with continuous press/release animation. Suitable for navigation and feature cards.
- `SetContentAlignment(Center, Center)` centers Page/Card content; default `Stretch` keeps old behaviour.
- With no content, explicit `SetWidth/SetHeight` on `Card/Page` still applies; a `ScrollViewer` without content also returns its explicit/finite viewport size.
- `Card::UseCache()` defaults to false; setting a shadow does not implicitly enable caching. Opt in with `SetUseCache(true)`. `Page::UseCache()` = false.

###chapter: PageHost (page host / transitions)

```cpp
enum class TransitionDirection { Left, Right, Up, Down };
enum class TransitionEasing { Linear, EaseInOut, EaseOut };
void AddPage(std::shared_ptr<Page>);  void RemovePage(int);  void ClearPages();
void NavigateTo(int index);   void SetCurrentIndexInstant(int index);
void SetTransitionDirection(...);  void SetTransitionEasing(...);  void SetAnimationDuration(float);
int GetCurrentIndex() const;  std::shared_ptr<Page> GetCurrentPage() const;
```
- During a transition it returns **both** source and target pages as visible children; `UpdateAnimation` updates each page only once (otherwise double speed).
- Page visibility synchronizes with the navigation target immediately: during a transition the source and target are visible and the others are hidden; focus inside the source page is revoked at once. After the transition only the target page remains visible.

###block_red_start
**Pitfall**

- `NavigateTo` is **asynchronous** (switches after the animation); `GetCurrentPage()`/`GetCurrentIndex()` may still be old during it.
- show/hide page content with `SetVisible()` (it calls `InvalidateLayout()`); do not poke the internal visibility flag, or it will be neither re-measured nor repainted.
###block_red_end

- **`Version`**: easing `v1.8.1`; **delayed hidden-page cache release (~1.2 s, recursive)** = `v1.18.0`; `MeasureOverride` **measures every page** = `v1.23.1` — page content shown/hidden at runtime (e.g. an `Expander` card revealed after a combo-box selection) re-lays out and hit-tests immediately, with no need to resize the window.

###chapter: TabView


###block_green_start
**Recommended**

- Add pages with AddTab; theme providers own tab fills, indicators and corners.
###block_green_end

###block_orange_start
**Warning**

- On tab switch/close release device resources for content host and child controls, not only the root brush.
###block_orange_end

See the "Containers & Scrolling / Tabs" chapter.

###chapter: Nested public types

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

###chapter: Static configuration

```cpp
inline static Backdrop DefaultBackdrop = Backdrop::None;
inline static DWORD     DefaultBackdropColor = 0xFFFFFFFF;   // pure white default, v1.17.0
static void SetDefaultBackdrop(Backdrop, DWORD tint = 0);
static void SetBackgroundParams(Backdrop which, const BackgroundParams&);
static void SetBackgroundParams(Backdrop which, AcrylicPreset);
static void SetDefaultFrameRateLimit(int fps);   // v1.14.2
static void SetDefaultAppIcon(HICON big, HICON small = nullptr);
static void SetProcessAppUserModelID(const std::wstring& id);
```

###chapter: Render driver (v1.27.0)

```cpp
enum class RenderDriver { Auto, Hardware, WARP, Unknown };
void SetRenderDriver(RenderDriver);
RenderDriver GetRequestedRenderDriver();
RenderDriver GetActiveRenderDriver();
bool IsRenderDriverReady();
std::wstring GetRenderDeviceName();
```
- **Call before the first `Window::Create` / D3D device creation**; calling after the device exists only records an error and does not switch.
- `Auto`: hardware first, fall back to WARP on failure; `Hardware`: force hardware; `WARP`: force software rasterization.
- `GetActiveRenderDriver()` returns the driver that actually succeeded; `GetRenderDeviceName()` returns the DXGI adapter name.
- **`Note`**: WARP only changes ZufyUI's own D3D11/D2D content rendering. WinRT Compositor, DWM composition and the Acrylic effect chain may still use the GPU. GPU usage approaches zero on a GPU-less Windows 10 VM because DWM itself is software in that environment.
- The demo accepts `--warp` / `--gpu`; the home page also has a restart-based switcher.
- **`Version`**: `v1.27.0`.

###chapter: Window per-element render-cache budget (v2.3.8)

Window keeps a soft budget and offscreen reclamation policy for per-element bitmap caches. Caches used by the current visible frame are never evicted; Card's default cache-off policy, shadow quality and every Provider's paint semantics stay unchanged.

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
**Recommended**

- Configure the application default once with static `SetDefaultRenderCachePolicy`; every window without an override inherits it. A window needing its own tuning calls `SetRenderCachePolicy`; `ResetRenderCachePolicy` clears the override and resumes inheriting the application default.
- Set `byteBudget` when limiting GPU/Private peaks on long pages; under pressure only the oldest offscreen entries are evicted, and a visible working set above budget may temporarily exceed it instead of rebuilding every frame.
- `offscreenGraceMs` controls how long an offscreen cache may remain before reclamation; `TrimRenderCache()` immediately force-evicts all offscreen caches and returns released bytes. Stats count actual bitmap pixels `width × height × 4`, including bleed/shadow expansion.
###block_green_end

###block_orange_start
**Warning**

- This is a soft budget and cache-lifetime mechanism. It does not change `SetUseCache(false)`, Card's default cache-off choice or shadow quality; do not interpret it as visible-content degradation.
- The application default applies only to windows without an override; changing it never replaces an explicit window override. `IsRenderCachePolicyOverridden()` reports whether the current window has one.
- An evicted element rebuilds its cache in the same frame when it scrolls back into view. `peakBytes`, `evictedBytes` and `evictions` are monotonic until the Window is recreated.
- Hidden, minimized or DWM-cloaked windows (for example another virtual desktop) pause the frame clock and animation advancement, then resume when visible again; do not replace visibility with foreground-focus checks.
###block_orange_end

- **`Version`**: `v2.3.8` adds window-level cache policy, statistics, forced trimming and DWM cloak awareness.

###chapter: Window partial presentation and dirty rectangles (v2.4.1)

Before every presentation Window walks the complete PaintPlan and compares stable element IDs, revisions, cumulative matrices, clips and paint order with the previous frame. Changes in content, size, transforms, insertion/removal or overlap order produce multiple old-union-new damage candidates, planned together with independent ranges from external requests, focus, Tooltips and Overlays. Partial mode normalizes at most `maxDirtyRects` pairwise-disjoint physical-pixel rectangles, restores the background for each, replays the scene once, and submits the complete list through one `Present1` call. Frames with no visible change can skip Present.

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
**Recommended**

- Start with `FullFrame`; after verifying range-aware global overlays, normal Tooltip geometry and no non-blocking Present dependency, set the window to `PartialWhenSafe`. Configure the application default with static `SetDefaultPresentDamagePolicy`; without a window override it directly drives the presentation path, while `SetPresentDamagePolicy` overrides it for one window and `ResetPresentDamagePolicy` restores inheritance.
- Acrylic blur is an independent surface; foreground content may use partial presentation only when the window explicitly sets `allowAcrylicContentPartial = true`. Call `RequestFullRedraw()` whenever a full-window frame must be forced.
- A normal element's `bleed + shadow extent` enters PaintPlan whether or not offscreen caching is enabled. If `RenderContent()` bypasses the base element tree, it is forced to full frames after the first frame and counted in `fallbackCustomRender`. If the override still calls the base but adds direct drawing, report the old-union-new client-area DIP region through `RequestPresentDamage(Rect)` for every visual change; use `RequestFullRedraw()` when the region is unbounded or completeness cannot be proved.
- Self-painted composite controls may call `RequestRepaint(Rect)` for local changes in `GetArrangedRect()` coordinates; the window maps ancestor transforms/clips and keeps distinct local ranges on the same element. Ordinary controls keep using the argument-less `RequestRepaint()`. A whole-element request already pending in that frame cannot be narrowed by a later local hint. Repeated `RequestPresentDamage(Rect)` calls likewise keep their independent ranges.
- Inspect `GetPresentDamageStats()` for `framesFull`, `framesPartialAccepted`, `framesSkippedNoDamage`, `dirtyRectsPredicted`, `dirtyRectsSubmitted`, `pixelsComposed`, `pixelsDeclaredDirty` and each `fallback*` reason. In the Demo, “Window properties → Rendering and transitions” switches policies and the experimental purple overlay; it marks each region actually updated by the frame.
###block_green_end

###block_orange_start
**Warning**

- `maxDirtyRects` values below 1 are treated as 1. Each candidate becomes physical pixels with a 1px guard for anti-aliased edges. Overlapping ranges are coalesced; when candidates still exceed the budget, pairs are combined by final added area including any further intersections absorbed by the expanded box. When the final rectangles' total area reaches `fullRepaintAreaRatio` of the client area, presentation falls back to a full frame. Values `<= 0` or non-finite disable the threshold, values greater than `1` are treated as `1`, and hits increment `fallbackAreaRatio`. A frame with more than 64 independent candidates uses one conservative bounding rectangle instead of large combinatorial searches on the UI thread, so it may trigger the area fallback more readily.
- `dirtyRectsPredicted` accumulates the final planned rectangle count and `dirtyRectsSubmitted` the count actually presented successfully. `pixelsDeclaredDirty` and `pixelsComposed` accumulate declared/composed areas after a successful commit. `framesFull` and `framesPartialAccepted` count successfully presented frames only.
- First paint or an unconfirmed baseline after swap-chain recreation, the single full-frame transaction of a theme switch, an explicit full-redraw request, Present retries/device recovery, non-blocking Present, window move/size, an unbounded `DrawOverlay` and debug highlighting still submit a full frame. Unsubscribing or bounding an unknown overlay first erases its unknown pixels with a full frame. After the theme transaction, later updates return to partial presentation. Range-aware `DrawOverlay` and active Tooltips use their declared and previous ranges for partial presentation. Failure of `EnsureSwapBackBuffer`, `EndDraw` or `Present1` keeps a sticky full-frame requirement until a successful commit; retries, occlusion and device recreation must not clear it.
- `RequestPresentDamage(Rect)` records client-area DIP bounds; it does not redraw the scene for you. Direct drawing must honor the active clip and repaint complete content within each range. It affects only subsequent visual changes and cannot retroactively clear pixels already in the swap chain, so report old union new before committing a change. Multiple local rectangles replay through one geometry mask, so `RenderContent()` and `DrawOverlay` are still each called once per frame. Custom painting that calls `Clear`, reads prior destination pixels, or uses destination-dependent blending on the partial path should request full frames instead.
- `SkipUnchanged` is available only with `Backdrop::None`; `PartialWhenSafe` on Acrylic requires explicit opt-in. Turning the experimental overlay off triggers one full redraw to erase purple pixels already written into the swap chain.
###block_orange_end

- **`Version`**: `v2.4.1` adds PaintPlan/DamagePlan partial Present, unchanged-frame skipping, policy/statistics APIs, forced full redraw and the experimental dirty-region overlay; `v2.4.2` makes application defaults and the area threshold effective, covers uncached shadow/custom-paint bounds, completes Present failure recovery and adds `RequestPresentDamage()`; `v2.5.0` adds range-aware Overlay, old-union-new Tooltip/Combo damage, `RequestRepaint(Rect)`, leaf-only terminal animation frames and single-transaction theme switching; `v2.5.1` activates four multi-rectangle slots by default, one masked replay, multi-RECT `Present1`, final planned-area fallback and success-only statistics, and tightens swap-chain baselines, cache failure and transparent passive hover.

###chapter: Creation / lifecycle

```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;  HWND GetHwnd() const;  int GetId() const;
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
- `SetNonBlockingPresent` / `SetDisplayFramePacing` are off by default and on for menus by default; `SetFrameRateLimit` independently constrains default blocking and non-blocking Present and supports runtime changes back to 0 or to a new limit. `GetDisplayRefreshHz()` returns the current monitor refresh rate (60 when unknown).
- `SetAnimationsPaused(true)` preserves every animation's current phase, stops frame continuation and clears the active set; input and static repaints still work. On resume, the first frame consumes the normal clamped step without catching up wall-clock time.

###block_red_start
**Pitfall**

- `Create` does **not** auto-`Show` (since v1.8.0). `RunModal` disables the owner (`EnableWindow(FALSE)`) and deliberately does **not** use `IsDialogMessage`.
- `Create` requires the current UI thread to be an STA. If it was already initialized as MTA, creation fails with an error before any HWND is created. Layout, drawing, input, OLE and the UIA provider share this STA contract.
###block_red_end

###chapter: Window privacy and borderless fullscreen (v2.0.1)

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
- `ExcludeFromCapture` maps to `WDA_EXCLUDEFROMCAPTURE` and requires Windows 10 2004+; `MonitorOnly` maps to the compatible `WDA_MONITOR` protected-content behaviour. `Allow` restores capture.
- A per-window setting applies immediately to an existing HWND; if set before creation it is cached and applied during `Create` / first show. `SetApplicationDisplayAffinity` updates every current window and becomes the default for future windows.
- The setter return value reports whether the system accepted the policy; failure does not close the window. Inspect `IsDisplayAffinityApplied()` and `DisplayAffinityChanged` for the actual state.
- Fullscreen is a borderless cover of the current monitor; it does not change display resolution or take exclusive display ownership. Entering saves window style, placement and title-bar state; exiting restores them, and DPI/display changes refit the monitor.
- Fullscreen hides the custom title bar by default. Menu bars, status bars and page content remain application-controlled.

###block_red_start
**Pitfall**

- Capture protection is Win32 `SetWindowDisplayAffinity`, not a DWM corner/material attribute; support varies by Windows version and graphics capture backend, so always check the result.
- Fullscreen requires a created HWND. Do not call the same direction repeatedly from `FullscreenChanged`; query `IsFullscreen()` first.
###block_red_end


###chapter: Temporary key handlers (v1.25.0)

```cpp
using KeyHandler = std::function<bool(int)>;
int  AddKeyHandler(KeyHandler handler);
void RemoveKeyHandler(int id);
```
- Called after `OnWindowKeyDown` and before the focused element; returning true marks the key handled.
- Handlers run in registration order; `AddKeyHandler` returns an id and `RemoveKeyHandler(id)` unregisters it.
- For temporary Esc handling in drawers/popups; remove on close/detach/destruction.
- **`Version`**: `v1.25.0`.

###block_red_start
**Pitfall**

- every key press copies a handler snapshot first; calling `RemoveKeyHandler` inside a callback does not cancel the current pass, and a just-removed handler may still run once.
- returning true swallows the key: the focused element and later handlers never see it. Do not unconditionally consume Tab/Enter/Esc.
- handlers usually capture a raw `this`; the owner must remove them before destruction, otherwise a live window can call back into a dangling object (`Drawer` handles this automatically).
- handlers run on the UI thread; do not block for long and do not add/remove them from other threads.
###block_red_end

###chapter: Three ways to create a window (which to pick)

| Way | Code | Ownership | Message loop | Use for |
|---|---|---|---|---|
| Stack value | `Window w; w.Create(...); w.Show(); app.Run();` | You (scope) | shared `Run()` | single main window, simple lifetime |
| `shared_ptr` | `auto w = app.CreateWindow(...); w->Show(); app.Run();` | `shared_ptr` refcount | shared `Run()` | multiple windows, dynamic create/destroy |
| Modal | `int r = w->RunModal(owner);` | same as `shared_ptr` | **nested** loop, blocks until closed | dialogs / confirmations |

###block_red_start
**Pitfall**

- `Window` is **non-copyable**; the stack form must **outlive `Run()`** (otherwise the loop still references a destroyed window).
- the `shared_ptr` from `Application::CreateWindow` **is the ownership** — dropping it destroys the window; `Create` also does not auto-`Show`.
###block_red_end

###chapter: Ownership / multi-window / size

```cpp
void SetOwner(Window*);  Window* GetOwner() const;
std::vector<Window*> GetOwnedWindows() const;
void HideOwnedWindows(); void ShowOwnedWindows();
void SetPosition(int x, int y);  void SetSize(int w, int h);   // DIP
void SetMinSize(int w, int h);
void SetOwnedMinimizePolicy(OwnedMinimizePolicy);
```

###block_red_start
**Pitfall**

- set `SetOwner` **before** `Create`, or the window gets its own taskbar button and does not minimize with the owner.
- `SetMinSize` **overrides** the content-based minimum. Without it, the minimum can be blown up by long text/charts (internally `rootElement->Measure(Size(0,0))`; with width 0 a wrapping Label reports its full single-line width). **Chart-bearing debugger windows set `SetMinSize` explicitly.**
###block_red_end

###chapter: Root content / capture

```cpp
void SetRootLayout(std::shared_ptr<Layout>);
std::shared_ptr<ColumnBox> GetRootColumnBox() const;   // default root: ColumnBox margin(20) spacing 10
void SetContextMenu(std::shared_ptr<Menu>);  void CloseContextMenu();
UIElement* HitTestElement(float x, float y);
void CollectDragRegions();  bool PointInDragRegion(float,float) const;
void MarkRepaint(UIElement*);   // marks only; does NOT schedule a frame
float GetDpiScale() const;  float GetClientWidthDip/HeightDip() const;
```

###block_red_start
**Pitfall**

- `MarkRepaint` takes a **non-owning** element pointer; do not keep it as a long-lived external pointer.
- `RequestRepaint()` → `MarkRepaint` does **not** schedule a frame. Frames come from the 16 ms `WM_TIMER` (when busy) or animation continuation. Historical note: forcing a frame here once caused a continuous re-render loop (severe stutter) — **reverted**.
###block_red_end

###chapter: Appearance / backdrop

```cpp
void SetBackdrop(Backdrop, DWORD tint=0);  Backdrop GetBackdrop() const;
void SetBackgroundColor(Color);
void SetContentOpacity(float opacity);
void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border);
void SetResizable(bool);   void SetTitle(const std::wstring&);
void SetIcon(HICON big, HICON small);   void SetAppIcon(HICON big, HICON small);
void SetSuspendAnimationsWhileResizing(bool);   bool GetSuspendAnimationsWhileResizing() const;
struct BackdropCacheStats { ... }; static BackdropCacheStats GetBackdropCacheStats();
```
- `SetIcon` sets this window's native icon and syncs the current custom title bar; `SetAppIcon` additionally updates the window-class icon for the taskbar/native frame. Both require `Create` first.
- Backdrop is **hand-rolled** (Acrylic = host backdrop + effect chain; Mica = cached wallpaper layer). Change params via `SetBackgroundParams` or `UIZSignals::ReloadAcrylic`.
- Mica uses process-level sharing: windows with the same wallpaper path/timestamp/size, virtual-screen bounds and Mica parameters share one baked surface, while each window retains only its SpriteVisual and offset. `GetBackdropCacheStats()` reports build/reuse/invalidation counts for diagnostics.
- Window corners are no longer a public API: Windows 10 keeps square corners to preserve DWM border/shadow, Windows 11 follows system rounding. Call Win32 DWM APIs yourself if you need custom corners, and handle Win10/Snap border/shadow risks yourself.
- **`Version`**: four-layer params `v1.8.1`; `SetContentOpacity` `v1.9.6`; process-level Mica cache statistics `v2.3.2`.

###chapter: Custom title bar

```cpp
void SetCustomTitleBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetCustomTitleBar() const;
bool HasCustomTitleBar() const;   void SetTitleBarVisible(bool);
CaptionMetrics QueryCaptionMetrics() const;
void Minimize(); void Maximize(); void Restore(); void MaximizeRestore();
bool IsMaximizedWindow() const;   void BeginSystemDrag();
// top menu bar / bottom status bar (window chrome, v1.19.2)
void SetMenuBar(std::shared_ptr<UIElement>);    std::shared_ptr<UIElement> GetMenuBar() const;
void SetStatusBar(std::shared_ptr<UIElement>);  std::shared_ptr<UIElement> GetStatusBar() const;
void SetMenuBarInTitleBar(bool on = true);      bool IsMenuBarInTitleBar() const;
void SetShowTitleText(bool on);                 bool IsShowTitleText() const;
```
- The custom title bar shows its icon and title text by default; a menu bar then sits at the top of the client area below the title bar. `SetShowTitleText(false)` hides the title and allows the menu bar to overlay the title bar; `SetMenuBarInTitleBar(false)` forces the menu bar to the client-area top. The status bar is pinned to the bottom and shrinks the root content height.

###block_red_start
**Pitfall**

- the custom title bar **does not participate in layout** — `Window` places it at `(0,0)` and shifts the root down by its measured height. Do not `AddChild` it manually.
###block_red_end

- **`Version`**: `v1.7.0`; `CaptionButton::Kind::Pin` = `v1.17.0`.

###chapter: Taskbar / thumbnails / jump list

```cpp
void SetTaskbarProgress(TaskbarProgress, ULONGLONG done=0, ULONGLONG total=0);  void ClearTaskbarProgress();
void SetTaskbarOverlayIcon(HICON, const std::wstring& = L"");  void ClearTaskbarOverlayIcon();
ZSignal<ThumbButtonId> ThumbButtonClicked;
void SetThumbButtons(...);  void UpdateThumbButton(ThumbButtonId, bool enabled);
void SetJumpList(...);  void Flash(int times=5, bool alsoTaskbar=true);  void FlashUntilForeground();
void SetAppUserModelID(const std::wstring&);
```
###block_orange_start

- **`Version`**: all `v1.9.6`.

###chapter: DPI

- Per-Monitor-v2 awareness set at static init (fallback `SetProcessDPIAware`).
- `WM_DPICHANGED` rebuilds the whole render chain and clears all caches.

###block_red_start
**Pitfall**

- element caches clear on DPI change, but child layout needs **no** manual re-measure.
###block_red_end

###chapter: Accessibility / signals

```cpp
void SetAccessibilityEnabled(bool);   bool IsAccessibilityEnabled() const;   // on by default, v1.17.0
UIElement* GetFocusedElement/HoveredElement/PressedElement() const;
void FocusElement(UIElement*);
ZSignal<> Activated, Deactivated;   ZSignal<bool*> Closing;   ZSignal<> Closed;
ZSignal<float, float> SizeChanged;   // client size in DIP
ZSignal<float> DpiChanged;           // DPI scale (96 = 1.0)
ZSignal<> BackdropUnsupported, DeviceLost;   ZSignal<HRESULT> RenderingError;
std::shared_ptr<Timer> CreateTimer(int intervalMs = 1000);
```
- `SizeChanged` fires on actual client-size changes in DIP (not when minimized); read the initial size with `GetClientWidthDip/HeightDip()`. `DpiChanged` fires first on a DPI change even if device rebuilding later fails; when the DIP client size changes, `SizeChanged` follows.

###block_orange_start

###block_red_start
**Pitfall**

- in `Closing`, set `*cancel = true` to veto the close. The parameter is `bool*` (not a reference).
- `FocusElement(e)` accepts only elements belonging to that window whose whole ancestor chain is visible and effectively enabled; hiding or disabling the current focus subtree clears focus. Window, page, and element transitions never retain a focus pointer in a hidden subtree.
###block_red_end

###chapter: Popup window behavior (v1.27.3)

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

- Center placement applies only when no explicit initial position was set; `SetPosition` marks it explicit.
- `FollowOwner` moves owned child windows with the owner; `MoveBounds` constrains drag and monitor/owner-client bounds.
- `CloseRequested` can veto; `ForceClose` bypasses veto but still performs normal HWND cleanup.
- The first `Show` advances a frame before showing, reducing blank first popup frames.

###chapter: Basic controls | Label, Button, TextBox, TextEdit, ComboBox

> Shared pitfalls: text layout is globally cached by `(text, box, format)`; change internal strings via setters (or you bypass invalidation); `Color` components are [0,1]; `SetEnabled(false)` ≠ `SetVisible(false)`.

###chapter: Label


###block_green_start
**Recommended**

- Use Label for read-only text, rich content and icons; align with `SetAlignment`, size images with `SetImage` + `SetImageFit`.
###block_green_end

###block_orange_start
**Warning**

- Wrapping needs a finite available width; constrain the parent or Label before judging measured height.
###block_orange_end

```cpp
enum class TextOverflow { Wrap, Ellipsis };
enum class HAlign { Left, Center, Right };   enum class VAlign { Top, Center, Bottom };
Label(const std::wstring& text = L"");   // default empty; no automatic "Label" text
void SetText(const std::wstring&);   std::wstring GetText() const;
void SetTextFast(const std::wstring&);   // pool rebind only: self-dirty, no bubble, no repaint
struct LabelRun { std::wstring text; std::optional<FontSpec> font; Color color = Color(0,0,0,0); bool underline = false; };
void SetRichText(const std::vector<LabelRun>&);  void ClearRichText();  bool HasRichText() const;
enum class RichTextClip { None, Clip, Ellipsis };  void SetRichTextClip(RichTextClip);  RichTextClip GetRichTextClip() const;
void SetTextColor(Color);   void SetTextOverflow(TextOverflow);
void SetAlignment(HAlign, VAlign);   void SetPadding(const Thickness&);
void SetBackgroundColor(Color);  void SetBackgroundCornerRadius(float);
void SetLineSpacing(float);  void SetMaxLines(int);   // only meaningful with Wrap
void SetImage(std::shared_ptr<Image>);   void SetIcon(Icon, float size=0);
void AddChild(std::shared_ptr<UIElement>);
std::wstring GetToolTip() const override;   // auto full-text tooltip when ellipsized (v1.17.0)
```

###block_red_start
**Pitfall**

- `SetTextFast` does not repaint — pooled containers (ListView/TableView) use it plus their own repaint. Direct use may look "not updated".
- when both image and glyph are set, **image wins**.
- `GetDesiredSize()` is only the last `Measure` result; measuring with `FLT_MAX` gives the ideal size, not the parent-constrained size.
###block_red_end
- Ellipsis decisions use the same 0.5 DIP tolerance as Arrange, preventing valid text from being elided at fractional font sizes.

- **`Version`**: `SetIcon` family `v1.13.0`; auto tooltip `v1.17.0`.

###chapter: Button


###block_green_start
**Recommended**

- Connect `Clicked`, use `SetText` for captions and `SetIcon` for icon buttons; clickable cards use theme hover/pressed fills.
###block_green_end

###block_orange_start
**Warning**

- `Clicked` is synchronous and may hide, disable or destroy the button; do not assume it survives after the slot returns.
###block_orange_end

```cpp
ZSignal<> Clicked;   ZSignal<bool> Toggled;     // Toggled needs SetCheckable(true)
ZSignal<int> DropSelected;   ZSignal<> DropMenuOpened;   // selected index / menu opened
Button(const std::wstring& text = L"Button");
void SetText/SetIcon/SetIconColor(...);
void SetColors(Color normal, Color hover, Color pressed);   void SetTextColor(Color);
void SetCornerRadius(float);   void SetHoverAnimationSpeed(float);
void SetCheckable(bool);  void SetChecked(bool);  bool IsChecked() const;
void SetAutoRepeat(bool enable, float intervalMs=400);
void SetAutoSizeToText(bool);   inline static bool AutoSizeToText;   // default true: grow to fit text
std::shared_ptr<Label> GetLabel();  void SetContent(std::shared_ptr<UIElement>);  void ClearContent();
void SetDropWriteBack(bool);  void SetDropOpenOnClick(bool);   // two independent switches (2x2)
void SetDropItems(const std::vector<std::wstring>&, int selected=-1);  void SetDropMenu(std::shared_ptr<Menu>);  void ShowDropMenu();
```
- Default `120×36`; `Clicked` fires whenever press+release are both inside the button (**click always calls back**).
- **Rich content**: the internal `Label` is a real child now, so `GetLabel()->AddChild(...)` children are laid out/composited/drawn; `SetContent` replaces it with any `UIElement`.
- **Drop 2x2**: `SetDropWriteBack` controls whether a menu selection writes its text back to the button; `SetDropOpenOnClick` controls whether the button opens the menu after `Clicked`. The menu is **single-select** (the previous choice is marked); selecting fires `DropSelected(index)`, readable via `GetDropSelectedIndex/GetDropSelectedText`. `SetDropItems` is the text-list shortcut; use `SetDropMenu` for custom menus.
- **Main area / expand zone**: clicking the main area always fires `Clicked`; the right expand zone (separated by a short, theme-coloured divider) **only opens the menu and never fires `Clicked`**; clicking a menu item fires only `DropSelected`, never `Clicked`. With `DropOpenOnClick=false` the main area only calls back; the expand zone still opens the menu.
- Mouse, keyboard, and UIA `Invoke` share the same activation path; a repeated MouseDown within one press is ignored. If an activation or `Toggled` callback hides, disables, or destroys the button, later logic never accesses the dead button; `DropOpenOnClick` opens the menu only when the button is still alive and available.
- Auto-repeat stops on key release, pointer cancellation, keyboard focus loss, hiding, or window detachment. Dropdown selection tracks `MenuItem` object identity rather than a stale index: after reordering, `GetDropSelectedIndex()` returns the new position; after removing the item it returns `-1`; and callbacks are not dispatched after the button, menu, or item has been destroyed.

###block_red_start
**Pitfall**

- `IsChecked()` is meaningless unless checkable; `SetContent` lays out inside the rect left after `padding` and the right arrow.
###block_red_end

- **`Version`**: since `v1.21.0` a Button **grows to fit its own text by default**; `v1.23.3` adds rich content and the drop 2x2 combinations.

###chapter: TextBox (single-line)


###block_green_start
**Recommended**

- Use `SetText/GetText`, `TextChanged`, max length and filters as separate explicit options.
###block_green_end

###block_orange_start
**Warning**

- Text callbacks and dragging can change element/window lifetime; keep weak/window-id ownership and recheck after callbacks.
###block_orange_end

```cpp
ZSignal<const std::wstring&> TextChanged;   ZSignal<> ReturnPressed;
void SetText(const std::wstring&);   // strips \r\n, truncates to maxLength, clears undo
void SetPlaceholder(...);  void SetPasswordMode(bool);  void SetMaxLength(int);   // -1 = unlimited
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
**Pitfall**

- `SetImeEnabled(false)` suppresses IME/on-screen keyboard (`IsTextInput()` returns `imeEnabled_`).
- programmatic `SetText` does **not** create an undo step.
- `SetMaxLength` counts UTF-16 code units; when a length cut would split a surrogate pair, truncation backs up to before the high surrogate so the pair is never split. User typing and paste both pass through the input filter, length limit, and whole-surrogate-pair validation; when an insertion is rejected, the text remains unchanged.
- A read-only or disabled `TextBox`/`TextEdit` does not accept drop insertion. Detaching from a window (including the detach phase of a cross-window move) clears focus, hover, mouse capture, pending surrogates, and IME composition state so stale input state cannot enter another window.
###block_red_end

- **`Version`**: error/indicator/IME `v1.12.0`; `v1.18.0` fixes shift+click semantics.

Password mode is hidden by default; the eye button on the right toggles masked/plain text. Use `SetRevealPassword` / `TogglePasswordReveal` from code, and `SetPasswordRevealButtonVisible(false)` to hide the button.

###chapter: TextEdit (multi-line editor / viewer) — v1.18.0


###block_green_start
**Recommended**

- Use TextEdit for interactive editing or a read-only viewer; consume the wheel only inside its own scroll range.
- For long logs prefer `AppendPlainText()` or `ReplaceRange()` range updates; use `GetTextView()` for read-only scans/prefix checks instead of copying the whole document with `GetText()`.
###block_green_end

###block_orange_start
**Warning**

- At the local scroll boundary the wheel must return false to an outer ScrollViewer, otherwise page scrolling appears stuck.
###block_orange_end

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // clears undo
std::wstring_view GetTextView() const;   // zero-copy view valid until the next edit
void SetText(const std::wstring&);  void SetText(std::wstring&&);   // rvalue move avoids a full copy
void AppendPlainText(...);  void InsertPlainText(...);
bool ReplaceRange(int start, int length, const std::wstring& replacement);   // one undo step
void SetRichText(const std::vector<std::vector<TextRun>>&);   // forces read-only; TextRun{ text, font, color, underline }
void SetReadOnly(bool);  void SetShowLineNumbers(bool);  void SetShowNewlines(bool);
void SetWrapMode(WrapMode);  void SetTabSize(int);  void SetInsertSpaces(bool);
int GetCursorLine/Column() const;  void SetCursorLineColumn(int,int);   // 0-based
void SelectLine(int);  void SelectWordAt(int);  bool Find(const std::wstring&, bool fwd=true, bool matchCase=false);
void EnsureCursorVisible();  float GetScrollOffsetY() const;  void SetScrollOffsetY(float);
bool UseCache() const override { return false; }
bool AcceptsTab() const override { return !readOnly_; }
```
- Default `Consolas 14`, `320×160`, tabSize 4.
- Ordinary input, deletion, paste, drag, IME, `AppendPlainText`, range edits and undo/redo rebuild DWrite layouts only for affected lines; `SetPlainText` uses a common-prefix/suffix diff to reuse unchanged line cache entries.
- **`Version`**: `v2.3.3` adds `ReplaceRange` / `GetTextView`, rvalue setters, incremental line caching and local undo records.
- **`Version`**: since `v2.3.4`, full history stores lightweight `LineMetrics` only; DWrite layouts are lazily created for the current viewport and evicted through a 64–1024-entry LRU. Drawing, selection, gutter and hit-testing stay viewport-bounded. Unvisited lines use layout-free estimates that are measured and corrected when they enter the viewport.

Minimal example:
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // give it a size or let the layout fill it
```

###block_red_start
**Pitfall**

- Changing wrap width clears all line metrics and cached layouts; the virtual viewport still recreates DWrite layouts only for visible lines instead of allocating 100k historical layouts up front.
- Global geometry changes such as font, wrap mode or tab size deliberately clear geometry caches; ordinary text edits do not.
- rich text is **read-only**; line/column APIs are **0-based**.
- because `AcceptsTab` is true, Tab **inserts an indent** (not focus navigation).
###block_red_end

###chapter: ComboBox


###block_green_start
**Recommended**

- Fill options with `SetDropItems` or index APIs; theme painting renders hover/selection as inset full-row rounded items.
###block_green_end

###block_orange_start
**Warning**

- Closed body width, dropdown geometry and layout share one contract; set FillWidth/explicit width under finite parents.
###block_orange_end

```cpp
ZSignal<int> SelectionChanged;   ZSignal<> DropDownOpened, DropDownClosed;
void AddItem/SetItems/InsertItem/RemoveItemAt/ClearItems(...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;             // filtered/visible index
void SetSelectedSourceIndex(int);  int GetSelectedSourceIndex() const; // v1.15.0: source index
void SetItemDisabled(int visibleIndex, bool);   // persists by source index
void SetEditable(bool);  void SetFilterEnabled(bool);  void ApplyFilter();
void SetMaxPopupWidth(float);   float GetMaxPopupWidth() const;   // popup width cap
void SetAutoSizeToContent(bool);   bool IsAutoSizeToContent() const;   // default false
```

###block_red_start
**Pitfall**

- the dropdown draws on the global `DrawOverlay` and may exceed the control's bounds; the built-in panel and shadow use the same `OverlayDrawScope` DamagePlan rather than bypassing it.
- the popup defaults to a 360 px maximum width; long items ellipsize instead of stretching forever.
- the collapsed control keeps its configured width by default; opt into growth with `SetAutoSizeToContent(true)`.
- `GetSelectedIndex()` is the **filtered/visible** index; `SetItemDisabled` persists by **source** index (v1.15.0).
- `SetSelectedIndex` commits the internal selection, text, and collapsed state before emitting `SelectionChanged`; the callback may replace the data or destroy the control, and execution never touches the old data after it returns. Filtering preserves selection by source index first (stable even for duplicate text); insert/remove adjust the mapping, and automatic selection skips disabled items.
###block_red_end

- **`Version`**: dropdown geometry/state `v1.12.0`; source-index API `v1.15.0`; the dropdown arrow rotates with expansion progress (smoothstep, `v1.19.0`). Since `v1.31.0`, drawing, hover, click and width clamping share one animated geometry rectangle.

###chapter: Selection & input | CheckBox, RadioButton, RadioGroup, ToggleSwitch, Slider, NumberBox

> Several of these emit a "live" signal during the drag and a separate "commit" signal. The static `DrawBox` is shared with data views, so changing its look changes list/table/tree check rows too.

- State/value signals on `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, and `ProgressBar` are synchronous. Their state setters and mouse-down/drag/mouse-up paths check whether a callback destroyed the control and stop further access if so; callers must not assume the control still exists after a synchronous callback.

###chapter: CheckBox


###block_green_start
**Recommended**

- Drive business state through `SetChecked/IsChecked` and signals, not by guessing from colours.
###block_green_end

###block_orange_start
**Warning**

- Signals are synchronous; after a slot destroys the control, caller-owned raw pointers are invalid.
###block_orange_end

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
void SetSize(float);  float GetBoxSize() const;  Rect GetBoxRect() const;
static void DrawBox(...);
```
- `SetSize()` sizes only the checkbox mark. With a label, the natural control width is mark + 6 px + text; use `SetWidth / SetHeight` to constrain the whole outer bounds.

###chapter: RadioButton / RadioGroup


###block_green_start
**Recommended**

- Put mutually exclusive choices in RadioGroup; a standalone RadioButton only expresses its own checked state.
###block_green_end

###block_orange_start
**Warning**

- Deactivating the old item and activating the new one happen in one synchronous call; listeners must not rely on intermediate order.
###block_orange_end

```cpp
class RadioButton { ZSignal<bool> CheckedChanged; ZSignal<> Clicked; void SetChecked(bool); };
class RadioGroup  { enum class Orientation { Vertical, Horizontal };
                    ZSignal<int> SelectionChanged;
                    std::function<bool(int newIdx, int oldIdx)> SelectionChanging;   // false vetoes
                    int AddItem(const std::wstring&);   int AddItemSelected(const std::wstring&, bool selected);
                    int AddButton(std::shared_ptr<RadioButton>);   int AddButtonSelected(std::shared_ptr<RadioButton>, bool selected);
                    std::shared_ptr<RadioButton> GetButton(int index) const; int GetItemCount() const; void SetSelectedIndex(int); ... };
```

###block_red_start
**Pitfall**

- a lone `RadioButton` does not enforce exclusion — `RadioGroup` does.
###block_red_end

- **`Version`**: `v1.11.0`.

###chapter: ToggleSwitch


###block_green_start
**Recommended**

- Use `SetOn/IsOn` and the toggle signal for binary state; the control owns drag gestures.
###block_green_end

###block_red_start
**Error**

- The pill track and round thumb have their own geometry and must not be squared off by the generic corner setting.
###block_red_end

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // half-selected appearance
void SetSize(float w, float h);  void SetTrackSize(float w, float h);  Rect GetTrackRect() const;
inline static float DefaultAnimationDuration;   // full animation duration (s), default 0.18
```
- Default 50×24.
- `SetSize / SetWidth / SetHeight` define the whole control bounds; the track keeps its independent 50×24 size by default, adjustable with `SetTrackSize()`. A label uses the remaining width to the right of the track.
- Click toggles on **mouse up**; press and drag left/right makes the knob follow the pointer, and release commits based on drag progress >= 0.5. The track colour follows the drag progress.
- **`Version`**: since `v1.21.0` the knob/track/hover animation is **duration-driven ease-in-out**; `v1.26.0` adds WinUI3-style press-drag and changes the default duration to 0.18 s. `SetAnimationSpeed` still means "larger = faster" (converted to a duration multiplier).

###chapter: Slider


###block_green_start
**Recommended**

- Set min/max/value first, then step; let parent layout or FillWidth provide width instead of pinning it narrow.
###block_green_end

###block_orange_start
**Warning**

- Value signals fire continuously while dragging; throttle or defer expensive work to release.
###block_orange_end

```cpp
ZSignal<float> ValueChanged;   ZSignal<> SliderReleased;
void SetRange(float min,float max);  void SetValue(float);  void SetStep(float);  void SetSnapToStep(bool);
float GetDisplayValue() const;   // animated display value (thumb position); useful for debug/tests
```

###block_red_start
**Pitfall**

- `ValueChanged` fires **continuously** during a drag; commit with `SliderReleased`.
- Normal dragging is **immediate** (the thumb follows the pointer); only clicking the track or using `SetSnapToStep` eases the display value to the target/snap point.
###block_red_end

- **`Version`**: `v1.18.0` fixes the zero-width NaN path; `v1.26.0` distinguishes drag/click/snap easing and adds `GetDisplayValue()`.

###chapter: NumberBox (with internal SpinButton)


###block_green_start
**Recommended**

- Set range and step, then let NumberBox own validation and rejection of invalid commits.
###block_green_end

###block_orange_start
**Warning**

- Empty input, non-numeric text and out-of-range values are different cases; opt into empty values explicitly when needed.
###block_orange_end

```cpp
ZSignal<double> ValueChanged;   ZSignal<const std::wstring&> TextChanged;
void SetValue(double, bool fire=true);  void SetRange(double lo,double hi);
void SetStep(double);  void SetDecimals(int);  void SetWrap(bool);
void SetDefaultValue(double);  void ResetToDefault();
void SetReadOnly(bool);  bool IsReadOnly() const;
```

###block_red_start
**Pitfall**

- Numeric text accepts only an optional sign, decimal digits, and at most one decimal point; empty input, a bare sign, extra decimal points, whitespace, exponential notation, and `NaN`/`Inf` are invalid. Text outside `[min,max]` also shows the error state immediately. Invalid or out-of-range text keeps the previous valid value; blur or Enter neither commits it as 0 nor silently clamps it, while `Esc` restores the current valid value.
- `SetValue` accepts only finite values and clamps them to `[min,max]`; `SetRange` rejects non-finite values or `lo > hi`, `SetStep` falls back to 1 for non-finite/non-positive input, and `SetDecimals` is clamped to `0..12`. `SetDefaultValue` accepts finite values only.
- When editable, `Up`/`Down` step the value and `Esc` reverts uncommitted text; read-only mode blocks typing, step buttons, the clear button, the wheel, and arrow keys, and `SetEnabled` propagates to the inner text field. Step buttons commit the current valid edit first; if a `ValueChanged` callback re-enters and changes the value or destroys the control, the outer update stops immediately.
###block_red_end

- **`Version`**: `v1.12.0`; `ResetToDefault` error-clear `v1.12.2`.

###chapter: ProgressBar

```cpp
ZSignal<float> ValueChanged;
void SetValue(float);          // normalized to [0,1]
void SetRange(float min,float max);  void SetRangeValue(float);   // [min,max]
void SetIndeterminate(bool);   void SetIndeterminateBlockWidth(float);  void SetIndeterminateSpeed(float);
inline static float DefaultValueAnimDuration;   // value animation duration (s), default 0.22
```

###block_red_start
**Pitfall**

- `SetValue` is `[0,1]`, `SetRangeValue` is `[min,max]` — do not mix.
###block_red_end

- **`Version`**: since `v1.21.0` value changes are **eased** (internal `displayValue_`, duration-driven; the fill and the `%` text move together and stop on time). The same version fixes the **inner fill radius not matching the outer frame after stretching** (track/clip/border used the member `height_`; now all use `arrangedRect_.height / 2`).

###chapter: ProgressRing


###block_green_start
**Recommended**

- Drive the ring through Value/range APIs and size it from parent layout or explicit dimensions.
###block_green_end

###block_red_start
**Error**

- The ring and pill have dedicated geometry and must not be squared off by the generic corner token.
###block_red_end

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }
```
- **`Version`**: `v1.12.0`; `UseCache=false` `v1.12.2`; NaN/Inf guard `v1.14.0`.

###chapter: ScrollViewer


###block_green_start
**Recommended**

- Hand content to `SetScrollableContent` so the viewer owns viewport, scrollbars, clipping and wheel bubbling.
###block_green_end

###block_orange_start
**Warning**

- Content is measured against viewport width (twice when a vertical bar appears); avoid unbounded natural widths.
###block_orange_end

```cpp
enum class ScrollBarVisibility { Auto, Always, Hidden };
ZSignal<float,float> ScrollChanged;
void SetContent(std::shared_ptr<UIElement>);
void SetVertical/HorizontalScrollEnabled(bool);
void SetVertical/HorizontalScrollBarVisibility(ScrollBarVisibility);
void SetScrollBarWidth(float);  void SetScrollWheelStep(float);  void SetAnimationSpeed(float);
void ScrollTo(float x,float y,bool animated=true);  void ScrollBy(...);
float GetScrollOffsetX/Y() const;
```

###block_red_start
**Pitfall**

- `Hidden` still allows programmatic/wheel scrolling.
- Default wheel step is 42 DIP with `animationSpeed = 14` and frame-wise exponential smoothing; `SetScrollWheelStep` changes distance and `SetAnimationSpeed` changes convergence speed. High-frequency wheel/trackpad events no longer restart the animation origin.
###block_red_end

- **`Version`**: `v1.18.0` — `ScrollViewer::UseCache()==false`.

###chapter: ScrollBar (standalone, reusable)

```cpp
std::function<void(float value, bool animate)> ValueChanged;
explicit ScrollBar(bool vertical);
void SetRange(float value, float maxValue, float viewportSize);   // host pushes each frame
void SetBarWidth(float);  void SetMinLength(float);  void SetHitExtra(float);
void SetColors(D2D1_COLOR_F thumb, D2D1_COLOR_F hoverThumb, D2D1_COLOR_F track);
void SetIdleDelay(float);  void SetAutoShrink(bool);  void MarkActive();
inline static float ShrunkWidthRatio;   // default 0.30
```
- Drag → `animate=false`; track click → `animate=true`. Hover expands, idle shrinks; hosts reserve gutter space via `ShrunkWidthRatio`.

###block_red_start
**Pitfall**

- `ValueChanged` is a `std::function` (not `ZSignal`), signature `(float, bool)`.
- the idle-shrink countdown is **not** counted as an active animation — otherwise it put the whole window into animation mode and stopped data repaints from landing. Cost: idle shrink is **lazy** (triggered by the next frame).
###block_red_end

- **`Version`**: reusable since `v1.11.0`; `ShrunkWidthRatio` `v1.13.0`.

###chapter: SplitView


###block_green_start
**Recommended**

- Configure pane lengths and collapse state through the pane APIs; animated height/width participates in measure.
###block_green_end

###block_orange_start
**Warning**

- Collapse and expand share pane-side state; account for minimums and release easing when dragging.
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Vertical = left/right panes + vertical splitter
ZSignal<float> SplitChanged;
void SetFirst/SetSecond(std::shared_ptr<UIElement>);
void SetSplitRatio(float);  void SetSplitterWidth(float);  void SetMinFirst/MinSecond(float);
void SetInsufficientSpaceDefaultSide(int);  int GetInsufficientSpaceDefaultSide() const;
void SetAutoCollapseOnInsufficientSpace(bool);  bool GetAutoCollapseOnInsufficientSpace() const;
ZSignal<int> CollapsedChanged;   // 0=expanded 1=first pane 2=second pane
void SetCollapseEnabled(bool);   bool IsCollapseEnabled() const;   void SetCollapseThreshold(float);
void CollapseFirst/CollapseSecond();   void Expand();   bool IsFirstCollapsed/IsSecondCollapsed() const;
void SetExpandButtonColors(Color,Color,Color);   void SetExpandButtonSize(float w,float h);
void SwitchToFirst/SwitchToSecond(bool animate = true);  void SwitchToPane(int side, bool animate = true);
void SetSwitchAnimationDuration(float);  void SetSwitchAnimationEasing(Easing);
bool IsSwitching() const;  float GetSwitchProgress() const;  int GetActivePane() const;
ZSignal<int> ActivePaneChanged;   // 1=first, 2=second
bool UseCache() const override { return false; }
```
- **Collapse (`v1.21.0`)**: dragging the splitter near an edge shows a translucent directional preview over that pane; release animates its size to zero. The edge then exposes an expand button that eases back to `SetMinFirst/MinSecond` (or the previous ratio). Disable the whole feature with `SetCollapseEnabled(false)`.
- **Full-pane switch (v1.28.0)**: `SwitchToFirst/Second` slides from one fully expanded pane to the other (PageHost-style) even when both panes cannot fit at once; duration/easing are configurable, and the collapse state is committed with `ActivePaneChanged` when the transition finishes.
- When the available space cannot fit `minFirst + minSecond`, the expand button stays visible but is greyed out and non-interactive; it becomes enabled again when enough space returns.

###block_red_start
**Pitfall**

- `Orientation` naming is counter-intuitive (`Vertical` = vertical splitter, horizontal arrangement).
- the overlay is an internal `Overlay` **child element placed last** (the framework draws children in order), which is why it naturally ends up above both panes; do not try to paint such decorations from `SplitView::Draw` (the children would cover them).
###block_red_end

- **`Version`**: `v1.12.0`; NaN/Inf guard `v1.14.0`; collapse + expand button `v1.21.0`.

###chapter: Drawer (v1.25.0)


###block_green_start
**Recommended**

- Choose Overlay/Push/Permanent and an edge first, then supply content; Esc and outside-click close are built in.
###block_green_end

###block_orange_start
**Warning**

- An Overlay drawer's hit region must follow the visible rounded panel; its transparent base must not block the page.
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

Rounded scrim over content; dismiss with outside click or Esc. Good for navigation and filters.
###block_item_end
###block_item_start
**Push**

Content yields while the panel is open and participates in layout; good for list + detail side by side.
###block_item_end
###block_item_start
**Permanent**

Always open, no animation/scrim, `Close` ignored; good for persistent navigation or settings.
###block_item_end
###block_list_end

###block_green_start
**Recommended**

Use `Drawer` as the root layout or a `GridLayout` cell; Overlay for temporary content, Push when content should shrink, Permanent for long-lived navigation. Put panel content in `SetPanel` and the main content in `SetContent`.
###block_green_end

###block_orange_start

###block_red_start
**Pitfall**

- `SetContent` is the main content (covered/yielded by the drawer); `SetPanel` is the drawer panel. Putting panel content in `SetContent` skips the panel background, padding, rounded corners and shadow.
- `SetPanelSize` is the **outer** panel size; the default 16 px padding is subtracted from the panel content (e.g. outer `200` leaves `168` for content). Increase `SetPanelSize` or reduce `SetPanelPadding` when the panel needs more room.
- `Drawer` is a layout control and covers only its own arranged rect (the root layout or one `GridLayout` cell), **not** the window title bar/menu bar. Put it at the outermost level of the area you want to dim.
- `Open()` sets the target state and raises `OpenChanged` immediately; `Opened`/`Closed` fire only after the animation ends. `IsOpen()` returns the target state, not the current progress; use `IsAnimating()` / `GetOpenProgress()` during a transition.
- `Permanent` forces open, progress 1, no animation/scrim; `Close()` / `SetOpen(false)` are ignored. Switching back to Overlay/Push **does not auto-close**; call `Close()` explicitly.
- the scrim exists only in Overlay; `SetDismissOnScrimClick` / `ScrimClicked` work only with `SetModal(true)` and progress > 0. With `SetModal(false)`, clicks reach the content and `ScrimClicked` never fires.
- `SetScrimOpacity(0)` makes the scrim visually transparent but keeps modal hit-testing (clicks are still blocked); use `SetModal(false)` for click-through.
- `SetContentBorder` is drawn only in Overlay; Push/Permanent have no content border. The inner layers of `SetPanelShadow` are covered by the opaque panel background; only the outer shadow remains, and the border is painted last.
- Esc handling and `SetFocusOnOpen` require the `Drawer` to be attached to a `Window`; before attach, no Esc handler is registered and focus is not applied.
###block_red_end

- **`Version`**: `v1.25.0`.

###chapter: TabView


###block_green_start
**Recommended**

- Add pages with AddTab; theme providers own tab fills, indicators and corners.
###block_green_end

###block_orange_start
**Warning**

- On tab switch/close release device resources for content host and child controls, not only the root brush.
###block_orange_end

```cpp
struct Tab { std::shared_ptr<Label> label; std::shared_ptr<Page> page; bool closable; ... };
ZSignal<int> SelectionChanged;   ZSignal<int> TabCloseRequested;
int  AddTab(const std::wstring&, std::shared_ptr<UIElement> content=nullptr, bool closable=false, int id=-1);
int  AddTab(std::shared_ptr<Label>, ...);  int FindTabById(int) const;  int GetTabId(int) const;  bool RemoveTabById(int);
void InsertTab(int, ...);  void RemoveTab(int);  void ClearTabs();
void SetTabTitle(int, const std::wstring&);  void SetTabLabel(int, std::shared_ptr<Label>);  void SetTabContent(int, ...);
void SetSelectedIndex(int);  int GetSelectedIndex() const;
void SetTransitionDirection(PageHost::TransitionDirection);  void SetAutoTransitionDirection(bool);
```

###block_red_start
**Pitfall**

- content is hosted by an internal `PageHost`; `AddTab` auto-selects the first tab and raises `SelectionChanged`.
- `SetSelectedIndex`/switching is **asynchronous** (settles after the transition); `GetSelectedContent()`/index may be stale during it.
###block_red_end

- **`Version`**: `v1.11.0`; Label-based titles + `SetTabLabel` `v1.13.0`; locking `v1.15.0`.

###chapter: MenuItem


###block_green_start
**Recommended**

- Use the supplied normal/check/radio/submenu/row factories and put actions in Clicked or menu callbacks.
###block_green_end

###block_orange_start
**Warning**

- Callbacks can open modal dialogs; dispatch is queued so code never re-enters a Menu while it is being destroyed.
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
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
- A `StatusBar`'s default `SurfaceAlt` fill is multiplied by the active large-surface `SurfaceOpacity` (Fluent default 0.40), so the Acrylic / Mica backdrop remains visible. A custom Provider should not make the status bar fully transparent with `None`; override `Surface.Opacity` when a lighter or stronger tint is required.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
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
std::function<void()> onClosed;   // fired after the popup closes
void ShowAt(int screenX, int screenY);   void ShowAtCursor();   // standalone popup (tray / right-click)
```
- `AddRow` creates a horizontal row (`Type::Row`); children keep independent icon/text/enabled/danger/shortcut/submenu state. Each cell has its own hover area; the Row itself is not a clickable command.
- `MenuRowLayout::IconTop` puts the icon above centered text; `ContentFit` measures content before distributing width, while `Equal` divides the row evenly. Insert a vertical divider inside a Row with `Menu::MakeSeparator()`.
- `MenuItem::icon` is an independent `UIElement`; `SetGlyphIcon` / `SetImageIcon` create their own `Label`. Do not reuse one visual element across menu items.
- Menu callbacks are still deferred to the UI frame; a Row child callback fires exactly once.
- `AddCheckItemCb` / `AddCheckItemRadio` observe the menu item through a weak reference; if the item is deleted before the callback runs, the old callback expires and never accesses the destroyed object.

###block_red_start
**Pitfall**

- item callbacks are deferred via `PostToUIThread` (they often open modal dialogs; closing the menu on the current WndProc stack would cause UAF).
###block_red_end

###chapter: MenuWindowBase / MenuWindow


###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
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
- Popups use `WS_EX_NOACTIVATE|TOOLWINDOW|TOPMOST`, no DWM frame, return `MA_NOACTIVATE` so they never steal focus.
- An unconstrained menu measures every label, bold default item and shortcut column at full width instead of collapsing readable text to ellipses.

###block_red_start
**Pitfall**

- `CloseAll()` destroys HWNDs only; the object `shared_ptr`/`unique_ptr` destructs outside the message handler.
###block_red_end

###chapter: MenuBar / StatusBar (v1.19.2)


###block_green_start
**Recommended**

- Build a short-lived Menu with AddItem/AddCheckItem/AddSubmenu, then hand it to a Button, context menu or `ShowAt`.
###block_green_end

###block_orange_start
**Warning**

- Menus are temporary top-level objects; do not synchronously walk a closed menu from its own callback.
###block_orange_end

```cpp
class MenuBar : public UIElement {
    int AddMenu(const std::wstring& title, std::shared_ptr<Menu> menu = nullptr);   // auto-created if omitted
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
- `MenuBar` opens the entry's `Menu` on click (reusing the menu popup); hovering only highlights, it does **not** auto-expand; the open entry stays "pressed" until the menu closes.
- Attach to a window with `Window::SetMenuBar` / `SetStatusBar` (see "Custom title bar").
- **`Version`**: `v2.5.0` puts Fluent `SurfaceAlt × Opacity × SurfaceOpacity` into the actual `StatusBar::Draw()` paint multiplier, verified by an offscreen WIC pixel regression as neither opaque white nor fully transparent.

###block_orange_start

###chapter: MessageBox / FastButton


###block_green_start
**Recommended**

- Always pass an owner window so centring, taskbar grouping and focus restoration follow the modal contract.
###block_green_end

###block_orange_start
**Warning**

- The caller's mouse capture is released before the modal loop, so the very first click cannot pass through or get lost.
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
- Enter = leftmost; ESC = Cancel/Close (else leftmost).

###block_red_start
**Pitfall**

- `ZufyUIWindowTool.h` `#undef`s the Win32 `MessageBox` macro — call `MessageBoxW/A` for Win32.
- `blocking=true` runs the modal loop **inside the constructor**; after `SetUserContent` there are no preset buttons, so you must `EndDialog`.
###block_red_end

###chapter: Data views | ListView, TableView, TreeView, TreeNode (virtualization, hide/filter/visible order)
```cpp
struct ViewLabelData { std::wstring text; std::vector<LabelRun> runs; Icon icon = Icon::None; float iconSize = 0; Color iconColor, textColor; };
struct AsyncLabelBatch { int first = 0; std::vector<ViewLabelData> rows; };
struct AsyncCellBatch { int first = 0; int cols = 0; std::vector<std::vector<ViewLabelData>> rows; };
using AsyncLabelFetcher = std::function<AsyncLabelBatch(int, int, AsyncCancelToken, AsyncProgress)>;
using AsyncCellFetcher = std::function<AsyncCellBatch(int, int, AsyncCancelToken, AsyncProgress)>;
```


###block_red_start
**Pitfall-heavy chapter**

- Since **v1.15.0** all three views are **viewport-virtualized + Label-pooled**.
- There are **two coordinate systems** — **source row index** (stable; legacy APIs/signals) and **visible order** (post hide/filter/sort). **Mixing them is the #1 bug source.**
- In virtual mode rows have no persistent `Label`; `SetTextFast` is the pool rebind path.
###block_red_end

###chapter: ListView


###block_green_start
**Recommended**

- Prefer `SetItemProvider` for large sets; bind item metadata to project objects instead of unstable indices.
###block_green_end

###block_orange_start
**Warning**

- When render-thread mode is enabled, sort/add/remove/swap operations must serialize with RenderGuard.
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
// virtualization (v1.15.0)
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
// check / per-item metadata
void SetCheckable(bool);  void SetItemChecked(int src,bool);  std::vector<int> GetCheckedIndices() const;
void SetItemDisabled(int src,bool=true);  void SetItemTextColor(int src,Color);  void SetItemToolTip(int src,const std::wstring&);
void SelectAll();  void ClearSelection();  void ClearMultiSelection();
std::vector<int> GetSelectedIndices() const;  std::vector<bool> GetSelectionStates() const;  bool IsIndexSelected(int) const;
```

###block_red_start
**Pitfall**

- `SortItems()` rearranges `items_` and **clears multi-selection/checks**; `SortView` only changes **visible order**.
- pooled text uses `SetTextFast`, and the container must re-measure on width change (`v1.18.0` adds `poolW_` to re-measure on width change, fixing stale ellipsis).
- `SetFilter` / `SetViewComparator` store the `std::function` **inside the control**; captures by reference can dangle. In virtual mode the comparator calls `GetItemText` for every comparison — snapshot text first for large tables to avoid repeated hash lookups.
- `SetItemHeight`, `SetRowHeight`, `SetItemHeightAt`, `SetRowHeightAt` and `SetNodeRowHeight` all clamp to ≥1; use the corresponding `Auto*` API for content sizing instead of passing 0.
- `ListView` button mode paints normal, hover and selected rows as inset rounded rectangles, and the Y-axis indicator eases between row centres.
###block_red_end

- **`Version`**: `BeginUpdate` `v1.9.6`; coords `v1.10.0`; virtualization/hide/filter/visible order `v1.15.0`.

###chapter: ListView arbitrary content (v2.3.0)

Each ListView row can host any unparented `UIElement` in addition to the normal text `Label`. Button mode, rounded hover/selection backgrounds, the indicator and the built-in checkbox remain owned by ListView; custom content is arranged inside the button's real inner content rect.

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
**Recommended**

- Use `AddItemContent` / `SetItemContent` for fixed rows; use `SetItemContentProvider` for large lists so content is created only when a row first becomes visible.
- Interactive children such as buttons, inputs and checkboxes should implement `IsFocusable()` (or override `IsPointerInteractive()`); interactive clicks are consumed by the child, while clicking empty space in the row still selects the row.
- The caller owns data refreshes: after provider content changes call `NotifyChanged(first, count)`, or `NotifyReset()` for a full reload.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple rows; call `ClearItemContent` or replace the old row before reusing it.
- `MoveItem` / swaps / sorting move row content together with normal text; `RemoveItem` / `Clear` detach custom content but never destroy a `shared_ptr` still held by the caller.
- Virtual provider content is cached and owned by ListView; `NotifyChanged` invalidates that range and detaches it, recreating content through the provider when it becomes visible again.
###block_orange_end

- **`Version`**: `v2.3.0` adds arbitrary content, lazy providers, unified button-mode content bounds and interactive routing.

###chapter: ListView auto row height and async failure (v2.3.7)

ListView supports fixed row height, per-source-row manual overrides and content-based auto measurement at the current width. Auto mode honors manual overrides; newly entering rows are measured lazily and compensated against the first visible row as a scroll anchor. Auto column/row caches never change their sample set because scrolling changed.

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
**Recommended**

- Enable `SetAutoItemHeight(true)` for rich-content rows or wrapping labels, then use `SetAutoItemHeightLimits` and `SetAutoItemHeightPadding` to bound height and vertical inset.
- When an async provider throws, supply explicit loading/failed text with `SetAsyncPlaceholder`, subscribe to `AsyncLoadFailed` or read `GetAsyncLoadError()`, and call `RetryAsyncLoad()` only from an explicit user action/backoff.
###block_green_end

###block_orange_start
**Warning**

- Previously loaded rows remain displayable after a failure; failure never enters an unbounded automatic retry loop. `RetryAsyncLoad()` returns `true` only in the failed state and schedules missing ranges again.
- Manual `SetItemHeightAt` / `SetAutoItemHeight(false)` changes the row-height policy. After content size changes call `NotifyChanged` or `RecalculateItemHeights`; do not rely on scrolling to trigger a hidden full re-measure.
- Async label/row batches must return exactly the requested `first` index and row count; a contract mismatch enters the failed state, emits `AsyncLoadFailed`, never writes bad rows into cache and never retries automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds per-source-row height overrides, auto item height and limits, async placeholders/failure state and retry queries.

###chapter: TableView


###block_green_start
**Recommended**

- Columns, rows and cells come from source/provider APIs; invalidate caches when widths or visibility change.
###block_green_end

###block_orange_start
**Warning**

- Rich cells and plain-text cells are separate paths; remap row/column metadata after sorting or deleting columns.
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
void SetHeaderLabel(int,const std::wstring&);  void SetColumnWidth(int,float);   // min 40
void SetColumnAlignment(int, TextHAlign);   void SetRowHeight(float);  void SetRowHeightAt(int,float);
void SetColumnVisible(int,bool);
void SetStretchLastColumn(bool);  bool GetStretchLastColumn() const;   // default true
// virtualization (v1.15.0; all by source row): SetItemHidden/SetFilter/SetViewComparator/SortView/VisibleCount/SourceOfVisible/VisibleOfSource
// selection / check / metadata
void SetSelectionMode(SelectionMode);  void SetCurrentCell(int,int);  void SelectRow/Column(int);
void SelectRowNoScroll(int);  void SetCurrentCellNoScroll(int,int);
struct CellHit { int row = -1, col = -1; explicit operator bool() const; };
CellHit HitTestCellAt(float x,float y);  float GetScrollOffsetY() const; void SetScrollOffsetY(float);
void SelectAll();  void ClearSelection();  std::vector<std::pair<int,int>> GetSelectedCells() const;  std::vector<int> GetSelectedRows() const;
void SetCheckable(bool);  void SetRowChecked(int,bool);  void SetRowDisabled(int,bool);
void SetCellTextColor(int,int,Color);   void SetCellToolTip(int,int,const std::wstring&);
void SetColumnComparator(int, std::function<bool(const std::wstring&,const std::wstring&)>);  void SortByColumn(int,bool=true);
```

`HitTestCellAt` uses the same header, scrollbar and row metrics as mouse routing. `SelectRowNoScroll` / `SetCurrentCellNoScroll` restore a selection identity without moving the viewport; `GetScrollOffsetY` / `SetScrollOffsetY` expose the current scroll position.

`SetStretchLastColumn(true)` (default) gives spare viewport width to the last visible column when the total visible column width is narrower than the viewport; `SetStretchLastColumn(false)` restores fixed widths. The stretch affects display width and hit geometry only: `GetColumnWidth` still returns the configured or auto-measured width, scroll ranges use the unstretched total, and hiding the last column transfers the remaining width to the previous visible column. `DataGrid` inherits the same policy.

###block_red_start
**Pitfall**

- default `Cell` selection; row/cell metadata **remaps** with insert/remove/sort; hidden columns don't hit-test.
- `SetRowHeight` and `SetRowHeightAt` both clamp to ≥1; enable `SetAutoRowHeight(true)` explicitly instead of passing 0.
- Auto column width samples the first 128 rows in current view order by default; scrolling does not change the sample set. Use `SetAutoColumnWidthSampleRows(0)` to scan every row.
###block_red_end

###chapter: TableView arbitrary content, auto sizing and async failure (v2.3.7)

Any `UIElement` can be hosted in a cell. Auto column width, auto row height, async failure state and retry are explicit APIs; provider content is bound on demand inside the visible area and detached from its parent when invalidated.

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
**Recommended**

- Interactive controls inside cells consume their own clicks; empty cell space still follows table row/cell hit rules. Use `SetCellContentProvider` for large tables instead of creating every cell up front.
- Auto column width uses a stable sample set (first 128 rows by default). If a column can exceed that window, configure `SetAutoColumnWidthSampleRows(n)` at startup or pass `0` to scan all rows; scrolling never changes the measured width.
- On async cell failure show the failed placeholder while retaining the last successful cache, subscribe to `AsyncLoadFailed`, read `GetAsyncLoadError()`, then explicitly call `RetryAsyncLoad()` / `RetryCells()`.
###block_green_end

###block_orange_start
**Warning**

- One `UIElement` cannot be bound to multiple cells; replacing content detaches the old parent but never destroys a `shared_ptr` still held by the caller.
- `SetColumnWidth` is a per-column manual override; only `ClearColumnWidth` returns that column to auto width. Manual row-height overrides take precedence over auto row height.
- TableView has no `NotifyChanged` / `NotifyReset`; after provider data changes call `RefreshCells()`, and refresh auto metrics explicitly with `RecalculateColumnWidths()` / `RecalculateRowHeights()`. Scrolling or repeated selection inside the view never invokes the provider again.
- Async cell batches must match the requested `first`, total `cols`, row count and per-row width exactly; a mismatch enters the failed state and emits `AsyncLoadFailed`, never writes into another row/column and never retries forever automatically.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary cell content, auto column/row sizing, stable sampling, async failure state and retry.

###chapter: TreeNode (plain struct)

```cpp
enum class CheckState { Unchecked, PartiallyChecked, Checked };
std::vector<std::shared_ptr<Label>> columns;   // one real Label per column; col0 = node text
std::weak_ptr<TreeNode> parent;                // weak! use .lock()
std::vector<std::shared_ptr<TreeNode>> children;
bool expanded;  int depth;  void* userData;
bool hasChildren;  bool hasChildrenHinted;
std::wstring icon;  bool checkable;  CheckState checkState;  bool selected;  bool enabled;
std::wstring tooltip;   Color bgColor = Color(0,0,0,0);   // row background, v1.17.0
```

###block_red_start
**Pitfall**

- `parent` is `weak_ptr`; row background is the **`node->bgColor`** field (**no** `SetNodeBackgroundColor`).
###block_red_end

- **`Version`**: `bgColor` `v1.17.0`.

###chapter: TreeView


###block_green_start
**Recommended**

- Normal mode keeps hierarchy/header support; NavigationView uses single-column button mode with theme-owned row backgrounds.
###block_green_end

###block_orange_start
**Warning**

- Indicator height ratio is global: same-level moves ease on Y; cross-level moves settle Y then enter/ease-out on X.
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
void BeginUpdate();  void EndUpdate();                       // v1.15.0: defer BuildVisibleList (avoids O(N^2))
void SetLazyLoader(std::function<void(std::shared_ptr<TreeNode>)>);   // called before expanding a node
void SetNodeText(node,int col,const std::wstring&);   void SetNodeTooltip(node, ...);   void SetNodeIcon(node, ...);   void SetNodeHasChildren(node, bool);
void ExpandNode(node,bool);  void ExpandAll();  void CollapseAll();  void ExpandToDepth(int);
void SetExpandAnimationDuration(float seconds);  float GetExpandAnimationDuration() const;
float GetNodeExpandProgress(node) const;  bool HasActiveExpandAnimation() const;
void SetDefaultExpandDepth(int);                             // affects only future inserts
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
**Pitfall**

- `Search` keeps a hit node **plus its ancestor chain**; `SetDefaultExpandDepth` affects only **future** inserts; `CheckMode::Linked` auto-computes `PartiallyChecked`.
- `GetVisibleNodeAt` indexes the **visible list rebuilt after the latest update**, not the source/tree order.
- `MoveNode` refuses to move a node into its own descendant (returns `false` and leaves the tree unchanged); ignoring the return value makes the move look successful.
- Node expansion/collapse uses a 0.18-second continuous, reversible animation by default: the subtree grows through its real height, child rows are revealed by ancestor clipping, and the chevron rotates with progress. Set the duration to 0 for immediate state changes.
- `SetButtonMode(true)` targets navigation: it forces one column, hides the header and grid, makes the root surface transparent without an outer border, disables marquee selection by default, and paints each normal, hover and selected row as an explicitly inset rounded button; `SetButtonSpacing` / `SetButtonCornerRadius` control spacing and corners.
- In button mode the rounded background covers the full row, including disclosure glyph, text and rounded indicator; the indicator's left edge aligns with the button's visible left edge. `NavigationView` starts with child pages collapsed and writes `ExpandChanged` back to its model, so rebuilding the visible list does not re-expand every page.
- The regular TreeView indicator is drawn independently of rows and uses two transitions: when old and new nodes have the same depth (or in button mode), X stays fixed and only Y eases like ListView; across depths, Y snaps to the target row while X holds briefly, then moves at a steady rate and decelerates smoothly into the target indentation. Vertical height keeps the same `IndicatorHeightRatio` convention as ListView and the rest of the library.
###block_red_end

- **`Version`**: `BeginUpdate`/`SetNodeText`/tooltip + concurrency `v1.15.0`; first-column ellipsis fix `v1.16.0`; `Get/SetScrollOffsetY` + `ScrollToNode` + `bgColor` `v1.17.0`; `SetStretchLastColumn` last-column fill `v1.27.2`.
- **v1.27.2 column fill**: `SetStretchLastColumn(true)` (default) gives the remaining width to the last column when total content is narrower than the viewport, preventing single-column Chinese labels from being truncated to `...` by the 40px minimum width; `SetStretchLastColumn(false)` restores fixed widths.

###chapter: TreeView arbitrary content, auto sizing and async failure (v2.3.7)

TreeView can host any `UIElement` in a node column, measure column width and node row height automatically, and expose separate failure text/state/retry paths for async node labels and on-demand child loading.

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
**Recommended**

- For switches, buttons or composite layouts hosted in tree cells, keep a stable node identity for provider content; provider cache entries outside the virtual viewport are pruned and recreated on demand when scrolled back.
- Auto row height handles wrapped multilingual labels and custom content. Auto column width samples only the first 128 rows in current view order by default; `SetAutoColumnWidthSampleRows(0)` scans all rows, and scrolling never triggers hidden resampling.
- For on-demand child loading, use `IsNodeLoading` / `IsNodeLoadFailed` and call `RetryAsyncNodeLoad(node)` for that node. For async node labels use `AsyncLoadFailed` / `HasAsyncLoadFailed` / `RetryAsyncLoad`.
###block_green_end

###block_orange_start
**Warning**

- One element passed to `SetNodeContent` can belong to only one node column; replacement, clearing, virtual-cache collapse and reset detach the old parent without destroying the caller's `shared_ptr`.
- Manual `SetColumnWidth` / `SetNodeRowHeight` overrides automatic measurement for that column or node; `ClearColumnWidth` / `ClearNodeRowHeight` restore auto policy. Resizes of already-bound visible content are re-measured from cached controls on the next layout pass; other data/content changes still require explicit recalculation instead of relying on scrolling.
- `RetryAsyncLoad()` retries only batched node labels; retry a failed individual child load with `RetryAsyncNodeLoad(node)`. Failures never retry forever automatically.
- Node-label batches must match the requested `first`, `cols`, row count and per-row width exactly; otherwise they enter the failed state and emit `AsyncLoadFailed` instead of binding wrong data to other nodes.
###block_orange_end

- **`Version`**: `v2.3.7` adds arbitrary TreeView node content, auto column/row sizing, stable sampling, per-node async loading failure state and retry.

###chapter: Data-control Flyout editing (v2.3.0)

ListView, TableView, DataGrid and TreeView use an **independent Flyout** for user editing instead of embedding an editor inside a cell. Double-click, F2 or configured Enter opens the Flyout anchored to the target row/cell/node. The library never mutates caller data; the commit callback writes it back.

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
**Recommended**

- Built-in `Text / Number / Choice / Boolean` editors provide a consistent Flyout panel with an error label and Cancel / Apply buttons. Labels default to English; applications can call `DataEditController::SetLanguage(DataEditController::Lang::Chinese)` for Chinese titles including Edit value / Edit item, Enabled, Cancel and Apply. The same language state also covers TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors. When only the body matters, use `SetEditorFactory`.
- The factory's `content` is a completely caller-controlled `UIElement` (buttons, layouts, inputs, previews). Drive the session through `actions.commit()` / `actions.cancel()` / `actions.setError()`; provide `readValue`, or use `allowEmptyRead` with custom commit logic.
- To customize Flyout placement, alignment, size, arrow, shadow, dragging, Pin or background, use `SetEditorFlyout`; it receives the real `Flyout&` before every open.
###block_green_end

###block_orange_start
**Warning**

- The `content` returned by `DataEditorFactory` must be newly created and have no parent/window; the library adopts it as Flyout content and releases it on close.
- If `DataEditValidator` / `DataEditCommitter` returns `DataEditResult::Reject(message)`, the Flyout stays open and shows the error; only acceptance closes it and fires `EditCommitted`.
- Esc, outside click or `CancelEdit()` cancels and fires `EditCanceled` without calling the committer. Scrolling ordinary List/Table views cancels editing; DataGrid structural/source changes also cancel it.
- `DataGrid::SetEditor(sourceColumn, GridEditor::...)`, `EditCell`, `Undo` and `Redo` remain compatible; DataGrid continues to own its edit history.
###block_orange_end

- **`Version`**: `v2.3.0` adds Flyout editing, custom-content factories and Flyout configuration callbacks; `v2.4.2` adds baseline language switching through `DataEditController::SetLanguage()`; `v2.5.0` extends the same language state to list edit titles, TreeView's default first header, DataGrid validation/commit errors and async-load fallback errors.

###chapter: Charts | ChartBase, BarChart, LineChart, PieChart (v1.18.0)

> Header `ZufyUICharts.h`. `ChartBase` centralizes plot geometry, "nice" ticks, category axis, grid, legend, palette, internal scrollbars, sticky axes, hover/hit, Ctrl-zoom, drag-pan, entrance animation; `BarChart`/`LineChart` implement only `DrawData`.

Minimal example:
```cpp
#include "ZufyUICharts.h"
auto chart = std::make_shared<BarChart>();
chart->AddSeries(L"Sales");
chart->AddCategory(L"Q1"); chart->AddCategory(L"Q2"); chart->AddCategory(L"Q3");
chart->SetSeriesValues(0, { 12.0, 30.0, 22.0 });
chart->SetWidth(420); chart->SetHeight(260);   // size comes from the chart itself — set it or give a layout weight
root->AddChild(chart);
```

###chapter: ChartBase

```cpp
enum class AText { Left, Center, Right };   enum class AVert { Top, Center };
struct Series { std::wstring name; std::vector<double> values; Color color; };
inline static std::vector<Color> DefaultPalette;   // 8 colors
ZSignal<int,int> PointClicked;    // (series, category)
ZSignal<int> CategoryClicked;     // (category)

// data
void AddCategory(const std::wstring&);
void AddSeries(const std::wstring& name, const std::vector<double>& v = {});
void SetValue(int s, int c, double);
void SetSeriesValues(int s, const std::vector<double>&);      // resets + replays entrance animation
void UpdateSeriesValues(int s, const std::vector<double>&);   // repaint only, no animation (live)
void ClearData();
int CategoryCount() const;   int SeriesCount() const;

// config
void SetPalette(const std::vector<Color>&);   void SetSeriesColor(int s, Color);
void SetValueAxisRange(double min, double max);   void SetValueAxisAutoRange();
void SetValueTickCount(int n);   void SetValueTickStep(double);
void SetValueFormat(int decimals, const std::wstring& prefix=L"", const std::wstring& suffix=L"");
void SetShowGrid(bool);  void SetShowVGrid(bool);  void SetShowLegend(bool);  void SetShowValues(bool);
void SetShowCategoryLabels(bool);  void SetLabelFont(const FontSpec&);   void SetColors(Color axis, Color grid, Color label);
void SetStickyAxes(bool);   // sticky axes (on by default)
void SetAnimationEnabled(bool);   void SetAnimationDuration(float);
void SetCategoryWidth(float);   void SetPlotHeight(float);   void SetFitPlotSize(bool);
void SetReferenceLine(double value, const std::wstring& label=L"", Color c=...);   void ClearReferenceLine();
void SetVReferenceLine(int category, const std::wstring& label=L"", Color c=...);  void ClearVReferenceLine();

// extension points
virtual void DrawData(ID2D1RenderTarget*) = 0;
virtual void ComputeValueRange(double& lo, double& hi);
virtual void UpdateHover(float,float);   virtual void OnDataClick(float,float);
virtual std::wstring HoveredText() const;
```

###block_red_start
**Pitfall**

- a custom `ChartBase` subclass **must call `InitScrollBars()`** (as BarChart/LineChart do) or the internal scrollbars stay null.
- for live data use `UpdateSeriesValues` (no animation replay), not `SetSeriesValues`.
- wheel = Ctrl-zoom (0.4..3) / Shift-horizontal scroll / else vertical; drag pans only after > 4 DIP.
- area-fill baseline is clamped into the visible axis range, so auto-ranged charts don't flood the plot with the bottom band. `LineChart` keeps this off by design.
###block_red_end

- **`Version`**: `SetFillWidth/Height(true)` fills the parent axis when the parent gives a constraint; with no constraint (`avail=FLT_MAX`) and no explicit size it **falls back to the default `420×260`** (since v1.19.4; no longer collapses to 0). Charts default to weight 0 — use `SetFillWidth/Height(true)` or a stretch weight to fill the layout.

###chapter: BarChart


###block_green_start
**Recommended**

- Populate series/data first, then configure value axis, grid, legend and labels; animation only affects visual progress.
###block_green_end

###block_orange_start
**Warning**

- Live value updates should not replay entry animation; set explicit min/max to prevent axis jumping.
###block_orange_end

```cpp
enum class Orientation { Vertical, Horizontal };   // Horizontal implemented v1.18.0
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float);  void SetStackBarRatio(float);  void SetGroupGap(float);
void SetCornerRadius(float);  void SetBarOutline(float w, Color=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```

###chapter: LineChart


###block_green_start
**Recommended**

- Combine series, markers, area fill and axes through explicit chart APIs; separate data updates from style updates.
###block_green_end

###block_orange_start
**Warning**

- Colours, markers and area alpha are explicit visual state; theme changes must not leave stale paint values inside Draw.
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```

###chapter: PieChart (standalone UIElement)


###block_green_start
**Recommended**

- PieChart has zero default stretch weight; give it an explicit size or layout weight, then add slices.
###block_green_end

###block_orange_start
**Warning**

- Paint radius, hit radius and wheel zoom must share the same zoom value.
###block_orange_end

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=pie, 0.5=donut
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);   void SetPalette(...);
void SetZoom(float);   float GetZoom() const;   // v1.18.0: wheel zoom 0.4..4
bool OnMouseWheel(float,float) override;         // draw radius and hit-test share zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**Pitfall**

- `PieChart` default stretch weight is 0 — needs an explicit size or layout weight.
- labels use leader lines — on the right half, text is left-aligned just after the leader end; on the left half, right-aligned just before it.
###block_red_end

###chapter: Image / ImageManager / ImageDeviceCache

```cpp
class Image { int Width() const; int Height() const; bool IsNull() const; ... };
static std::shared_ptr<Image> Image::FromHBITMAP(HBITMAP, bool premultipliedAlpha = true);
class ImageDeviceCache { /* device bitmaps keyed by render target */ };
```

###block_red_start
**Pitfall**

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
- Same `id` re-`Add` becomes `NIM_MODIFY`; auto re-adds after Explorer restart.

###block_red_start
**Pitfall**

- with NOTIFYICON_VERSION_4 the right-click arrives as `WM_CONTEXTMENU` inside the callback and **double-click must be timed manually**. The custom callback message is `WM_APP+0x400`.
###block_red_end

- **`Version`**: `v1.16.0` fixed callback-message collision.

###chapter: System dialogs — FileDialog / ColorDialog (v1.16.0)


###block_green_start
**Recommended**

- Call the real Windows Shell file/colour dialogs and leave owner, filters, folder and multi-select policy to the caller.
###block_green_end

###block_orange_start
**Warning**

- Cancellation returns an empty optional, not an error; distinguish cancel, no selection and validation failure.
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- Based on `IFileDialog`/`ChooseColor`; `forceFilesystem=true` forces a filesystem path.

###chapter: App registration — AppInfo / RegisterApp


###block_green_start
**Recommended**

- Register an AUMID only when taskbar identity or notification grouping requires it, with explicit app identity.
###block_green_end

###block_orange_start
**Warning**

- Registration writes per-user registry/icon cache; require the explicit authorization macro and clean up what you created.
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);    // or Application::Instance().RegisterApp(info)
```
- By default only sets the AUMID (zero file/registry side effects); defining `ZUFYUI_ALLOW_APP_REGISTRATION` writes `%LOCALAPPDATA%\ZufyUI\AppReg\...` and `HKCU\...\AppUserModelId` (so Win10/11 toasts show the app name/icon); auto-cleans on exit.

###chapter: Native window host — `HwndView` (v1.23.0)

> Header `ZufyUIHwndView.h` (auto-included at the end of `ZufyUIWindowTool.h`). Embeds a WebView2 HWND controller, camera/capture window, third-party native control, or an out-of-process window into the ZufyUI layout.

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

- Implementation: creates a **normal Win32 top-level owned popup** as the host; `SetContentHwnd` re-parents the external HWND as its `WS_CHILD` (cross-thread/cross-process allowed) and shows it explicitly. Moving/resizing the host moves the child natively; the host client clips it, plus `SetWindowRgn` (element rect ∩ window client ∩ every ancestor `GetClipRect`, incl. the `ScrollViewer` viewport).
- **`v2.3.5` lifetime and sizing fix**: before re-parenting, `SetContentHwnd` strips top-level `WS_POPUP / WS_CAPTION / WS_THICKFRAME / WS_MINIMIZEBOX / WS_MAXIMIZEBOX / WS_SYSMENU` chrome and immediately sizes the external HWND to the current host client rect. Detaching from a window unregisters the overlay sync callback; destruction closes owned content and cleans up the host. The `WebView` adapter in `ZufyUIProfessional.h` also exposes `Close()` / `IsAttached()` and closes its Controller in the destructor.
- **`Cross-process risk`**: cross-process `SetParent` is technically legal but not recommended: it couples the input queues (one stuck process can freeze the other), blocks some window messages, can be intermittently unstable, and the target process may not know its window was re-parented. **Prefer same-process**; use cross-process only as a last resort.
- **`Convention`**: for "content goes into composition, no airspace" (web/video) use `CreateExternalVisual` below / WebView2 `CompositionController`.

###block_red_start
**Pitfall**

- the main window is `WS_EX_NOREDIRECTIONBITMAP + DComp`, so **child HWNDs are not composited**; do not use a normal child control. `HwndView` is an **airspace overlay** — always above the window content; in-window dropdowns/tooltips cannot cover it (menus are separate top-level windows and are unaffected).
###block_red_end

###chapter: External visual attachment — `Window::CreateExternalVisual` (v1.23.0)

For WebView2 CompositionController, video/capture, or anything that **renders into DComp**.

```cpp
IUnknown* Window::CreateExternalVisual();
void Window::SetExternalVisualBounds(IUnknown* visual, float x, float y, float w, float h);
void Window::RemoveExternalVisual(IUnknown* visual);
int  Window::AddOverlaySync(std::function<void()>);
void Window::RemoveOverlaySync(int id);
void Window::SyncOverlays();
```

- Returns a WinRT `ContainerVisual` (inserted at the top of the root visual) to pass to `controller->put_RootVisualTarget(visual)`; set its position/size in `Arrange` via `SetExternalVisualBounds` (DIP, converted to physical pixels internally).
- `AddOverlaySync/RemoveOverlaySync/SyncOverlays` let external-window hosts (e.g. `HwndView`) register a sync callback; usually not called directly.

###block_red_start
**Pitfall**

- on device loss/rebuild the visual tree is recreated → listen to `Window::DeviceLost`, call `CreateExternalVisual` again and re-attach.
###block_red_end

###chapter: Drag & Drop | Payloads, sources and drop targets


###block_green_start
**Recommended**

- Prefer element-level `SetDropTargetEnabled`/Drag signals; images can be drag sources and Expander exposes content/expanded APIs.
###block_green_end

###block_orange_start
**Warning**

- Every drag update rechecks visibility, enabled/read-only state and lifetime; hiding or destroying a target cancels the effect.
###block_orange_end

###block_red_start
**Error**

- Never reintroduce `IDragSourceHelper::InitializeFromWindow`; Shell can call `GlobalFree` on an error path and crash.
###block_red_end

> Drag & drop comes from `ZufyUIDragDrop.h` (already included at the end of `ZufyUI.h`). In-app default is MOVE, cross-app is COPY.

- Same-control text drag: the source deletes the original selection first, then inserts at the drop point (with left-shift fix); the target detects the private `ZufyUI.TextSource` format and skips the duplicate insert.
- `DragData` reads HGLOBAL payloads with `GlobalSize` bounds and never assumes termination: text missing `L'\0'` inside the buffer, an empty or malformed file list, or a format/storage mismatch yields an empty result; `GetFormatData` clears its output first.
- `DragDataBuilder` ignores text containing embedded NUL, empty file lists, path lists containing empty/NUL paths, and invalid custom format names; with no valid payload, `Window::BeginDrag` returns `DROPEFFECT_NONE`.
- Drop routing rechecks effective enabled state, visibility, read-only state, and object lifetime on every drag update; hiding, disabling, or destroying the target from a callback sends leave and cancels the effect. `IDataObject::SetData(..., fRelease=TRUE)` also releases `STGMEDIUM` on unsupported-format, storage-mismatch, and error paths.

###block_red_start
**Pitfall**

- `DragEventArgs.x/y` are **element-relative DIP** (not screen pixels).
- Drag routing never retains a raw target across callbacks; when a target/window is destroyed during `DragEnter`, `DragOver`, `DragLeave`, or `Drop`, its old hover and data object are cleared immediately. `BeginDrag` records the performed effect in an independent receipt, so destroying the source window during `DoDragDrop` never dereferences the dead window after the message loop returns.
- `Expander` drives its expanded height through `Measure`; it no longer writes the user-visible `height_`. The parent layout still shrinks/grows with the animation.
- The content is measured once even while initially collapsed; while expanded it always stays in `childrenView_`, so collapse/re-expand no longer loses the content.
- Content clipping keeps at least a 4 px bleed (plus the content's own bleed), so ComboBox borders/shadows/focus rings are not cut off.
###block_red_end

- **`Version`**: collapse/expand uses the same **smoothstep easing** as page transitions; the arrow **rotates** with that easing (collapsed points down → expanded points up). `v1.26.0` fixes first-expand measurement, lost content after collapse/re-expand, and content clipping.
- **`Version`**: the header **highlights** on hover (rounded); the `ComboBox` dropdown arrow is likewise a chevron that **rotates** with expansion.
- Image display uses `Label`: `SetImage` + `SetImageFit(true)` (scale to fully visible) + `SetDragSource` (drag-out).
- **`Version`**: whole-window receive — `Window::SetDropTargetEnabled(true)` + window-level `DragEnter/DragOver/DragLeave/Drop` (`x/y` = client-area DIP).
- **`Version`**: `Expander::SetIcon(Icon, size)` adds a leading icon; `TextEdit` undo/redo uses the standard scheme (both restore the selection and cursor of that point).


###chapter: Expander | Collapsible content card

###block_green_start
**Recommended**

- Supply collapsible content with `SetContent`, control state with `SetExpanded/Toggle`, and observe `ExpandedChanged`; `SetIcon` adds the title icon.
###block_green_end

```cpp
// ---- Expander: collapsible card ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // leading icon (None = none)
    ZSignal<bool> ExpandedChanged;
};

```

###chapter: SettingsList | Settings row list

###block_green_start
**Recommended**

- Give each row an icon, title, subtitle and click callback through `AddRow`; pass a stable id when needed and observe `RowClicked`.
###block_green_end

```cpp
// ---- SettingsList: settings row list ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```


###chapter: Theme system | Theme (v1.19.0+)


###block_green_start
**Recommended**

- Prefer semantic ThemeRoles and keep large surfaces around 40% opacity so the window Acrylic/Mica can show through.
###block_green_end

###block_orange_start
**Warning**

- Calling any `Set*Color` locks that control against future theme changes; leave colours unset when theme switching is required.
###block_orange_end

###block_red_start
**Error**

- `Backdrop` is the window base colour; once tinted explicitly the theme will not restore it for you.
###block_red_end

```cpp
// semantic color roles (look colors up by ROLE, not by control)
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

// app level
void ThemeManager::SetAppTheme(const Theme&);   void ThemeManager::SetLight/DarkAppTheme();
Theme& ThemeManager::AppTheme();   bool ThemeManager::IsDark();
void ThemeManager::SetSurfaceOpacity(float);   float ThemeManager::GetSurfaceOpacity();
// follow system (registry AppsUseLightTheme + DWM AccentColor; auto re-resolve on WM_SETTINGCHANGE etc.)
void ThemeManager::SetFollowSystem(bool);   bool ThemeManager::IsFollowingSystem();
bool ThemeManager::SystemPrefersDark();   Color ThemeManager::SystemAccent();   Theme ThemeManager::SystemTheme();
// test hook: emulate the system theme (bypass the registry)
void ThemeManager::DebugForceSystemTheme(bool enable, bool dark, bool highContrast);
// color remap: any hard-coded color → theme color (exact table; passthrough + keeps alpha on miss)
void ThemeManager::SetColorMap(std::unordered_map<uint32_t, Color>);   Color ThemeManager::Map(Color);
// Hook registration: returns a RAII HookHandle (auto-disconnect on destruction); own fixed hooks use RegisterHookPermanent.
HookHandle ThemeManager::RegisterHook(std::function<void(const Theme&)>);
HookHandle ThemeManager::RegisterSubtreeApplier(std::function<void(UIElement*, const Theme&)>);
// debug: theme name + each Role as AARRGGBB (debug channel cmd 23 GetTheme)
std::wstring ThemeManager::Dump();

// window level
void Window::SetTheme(const Theme&);   const Theme& Window::GetTheme();
void Window::SetUseAppTheme(bool = true);   bool Window::IsUsingAppTheme();   void Window::RefreshTheme();
ZSignal<Window*> UIZSignals::ThemeChanged;   // nullptr = app-wide
ZSignal<Window*> UIZSignals::ThemeReapply;   // re-apply to visible subtree after page/tab switch
```
- Color priority: **explicit instance color > window theme > app theme**. Once a control's `Set*Color` is called explicitly it is flagged "user-colored" and the theme **no longer overrides it**; all other controls follow the theme.
- `Theme::surfaceOpacity` defaults to `0.40` for large surfaces (Card, List/Table/Tree, Tab content, Expander, Drawer), allowing the window Acrylic/Mica through; High Contrast defaults to `1.0`. Adjust globally with `ThemeManager::SetSurfaceOpacity()` or per element with `SetSurfaceOpacity()` / `StyleTokens::SurfaceOpacity`.

###block_red_start
**Pitfall**

- `Backdrop` is the **window/background base color** (white in light, black in dark); after an explicit `SetBackdrop/SetBackgroundColor` tint, the theme no longer changes it.
###block_red_end

- **`Version`**: introduced in `v1.19.0`; window periphery (caption buttons) follows the **system** theme, not the window theme; `WM_SETTINGCHANGE/WM_THEMECHANGED/WM_DWMCOLORIZATIONCOLORCHANGED/WM_SYSCOLORCHANGE` auto re-resolve.

###chapter: Style Provider | resources, templates, states and custom paint (v2.0.0; expanded in v2.1.0)


###block_green_start
**Recommended**

- Start from the default Fluent fast path and override only needed tokens; add gradients, bitmaps, custom brushes or PaintOverride when required.
###block_green_end

###block_orange_start
**Warning**

- Cascade: defaults → app provider → window provider → element → part. More specific rules win; later rules break ties.
###block_orange_end

###block_red_start
**Error**

- A provider must not expand rounded bounds, alter clipping/hit/layout, or create a two-stage brighten-then-darken state animation.
###block_red_end

> A theme does not rewrite a control. It connects the control's existing paint logic to replaceable visual values. Animation, hit-testing, layout, scrolling and clipping remain the control's responsibility; the provider decides colors, fills, corners, borders, fonts and part templates.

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

- **Cascade order**: the control's existing Fluent defaults → app provider → window provider → element values (`SetStyleValue`) → element part values (`SetStyleValueForPart`). A later write wins, so the built-in Fluent appearance remains the exact baseline.
- The generic StyleProvider cache key includes animation progress, backdrop type and DPI; continuous progress is not cached and settled states use a per-entry LRU (512 by default, adjustable or disabled with 0).
- **Rule order**: `AddResourceRule` runs before state rules. In the same layer, more `controlType`, `part` and class constraints become more specific, and more required state bits also become more specific. Equal specificity follows insertion order, with the later rule winning.
- `StyleTokens` covers colors, fills, fonts, borders, corners, opacity, rows, headers, indicators and scrollbars. Use `StyleFill::None()` to let the window Acrylic/Mica backdrop show through a control.
- Control types and parts are semantic names such as `Button/root`, `TextBox/root`, `ListView/row`, `ComboBox/dropdown.item`, `Menu/item` and `Tooltip/root`. Providers never receive layout internals; they receive a `StyleQuery`.
- `ControlTemplate` / `TemplateNode` replace part structure, spacing and indicator metrics. When no template is returned, the control keeps its Fluent template.
- With no provider, a window uses the default Fluent fast path and does not build rule queries. A custom provider changes paint values only and must not change animation, hit-testing, scrolling or clipping.
###block_red_start
**Pitfall**

- Do not use a provider to expand a rounded visual beyond the control rectangle. Rounded fills are inset from the control bounds and must stay inside parent/list geometry.
- State animation must not darken before it lightens. Blend directly from the current visual value to the target value; apply this to buttons, dropdown rows and caption buttons as well.
###block_red_end

- `ResolveResources/ResolveState` can return radial-gradient, bitmap or custom brushes; `PaintOverride` takes over arbitrary Direct2D drawing at `Background / Content / Overlay`. Returning `true` from `Background` replaces default background drawing without duplicate painting.
- Template `measure / arrange / paint` callbacks enter the real layout and composition paths. `StyleSnapshot` and elements separately track `Default / Provider / Element / Part` origins. Resolution caches invalidate by Provider revision, stable element identity and style revision, class, part, state, item and default-value fingerprint.
- `DrawSurface` is a standalone imperative C++ layer surface: rectangle, rounded rectangle, ellipse, line, polyline, polygon, path, text, image and custom callbacks share one state-transition and hit-test model. It is not JSON or a declarative node.
- **`Version`**: v2.0.0 introduced resource/template/state providers; v2.1.0 adds radial/bitmap/custom brushes, three-stage `PaintOverride`, template callbacks, origin tracking and caching. Control-internal Acrylic composition can be supplied through `StyleFill::Bitmap/Custom`; a provider never changes the control's clipping bounds behind its back.

###chapter: Flyout / RichToolTip


###block_green_start
**Recommended**

- Use `SetContent` plus Trigger/Placement for a normal Flyout, Pin for persistent panels, and the RichToolTip struct for rich hints.
###block_green_end

###block_orange_start
**Warning**

- Flyout windows and anchor elements can be destroyed in different message loops; manage them with shared_ptr/weak lifetime.
###block_orange_end

###block_red_start
**Error**

- Do not assume an old Flyout message stack has finished when its button callback returns; Window message keep-alive must unwind it safely.
###block_red_end

- `Flyout` is a small application popup ported from the community ordinary-window path. It supports `Hover / Click / RightClick / Manual`, edge flipping, nesting, dragging, Pin, outside clicks, layered Esc close and focus restoration.
- `FlyoutFrame` paints a complete opaque surface from `ThemeRole::Backdrop`; `SetBackgroundColor` is an explicit override. `RichToolTip` is itself a passive, click-through Flyout, defaulting to a 450 ms open delay and 6 s duration.
- `HoverTick` is the window-level 16 ms lifecycle beat. Inactive popups synchronize their timer from `WM_WINDOWPOSCHANGED`, because `WM_SHOWWINDOW` cannot be assumed to arrive.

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

###chapter: Input hit shapes and layers


###block_green_start
**Recommended**

- Use HitShape for non-rectangular regions and InputLayers to route hover/press/wheel/touch on a custom surface.
###block_green_end

###block_orange_start
**Warning**

- A Modal layer returns blocked even outside its regions; transparent pixels are not automatically pass-through.
###block_orange_end

###block_red_start
**Error**

- Invisible, disabled or clipped regions must not hit-test; painting and hit testing must share one geometry.
###block_red_end

- `HitShape` uses local DIP coordinates and supports rounded rectangles, ellipses, polygons, `ID2D1Geometry`, and alpha masks from transparent bitmaps. `SetHitShape({})` restores ordinary rectangle hit testing; `SetHitTestVisible(false)` removes an element from hit testing completely.
- `InputLayers` is a UI-thread input stack for custom-drawn surfaces. It can layer `Modal / NonModal / PassThrough / Shared / Observe / Custom` policies and route Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, and Touch independently.
- `DrawSurface::SetInputLayers` integrates the router into layer Hover / Down / Up / Cancel handling. Coordinates become surface-local DIP and `Region::id` maps to the visual layer id. A `Modal` layer returns `blocked` even outside its regions, so lower layers cannot be selected; `InputRouted` exposes the press-time routing result.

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

###chapter: DataGrid / ViewDataSource | Synchronous/asynchronous data and paging

###block_green_start
**Recommended**

- Inject synchronous/asynchronous rows through ViewDataSource or an explicit provider; compose ordering, filtering and history at the data layer.
###block_green_end

###block_orange_start
**Warning**

- Check request revision and object lifetime before an async page returns; stale batches must never overwrite newer data.
###block_orange_end

###block_red_start
**Error**

- This is an imperative data source: it binds no ViewModel and parses no declarative column definition.
###block_red_end

- `ViewDataSource` or an explicit provider supplies rows; DataGrid adds column order, sorting/filtering, edit history, CSV import/export and Flyout cell editing.
- `DataGrid` inherits `TableView::SetStretchLastColumn(bool)` / `GetStretchLastColumn()`: by default the last visible display column absorbs spare viewport width; fixed-width demos can disable it explicitly.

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

###chapter: Common form and navigation controls | Date, colour, search, tags, navigation and input helpers

###block_green_start
**Recommended**

- Pick the control by name and set only the business properties it needs; all use imperative setters and signals.
###block_green_end

###block_orange_start
**Warning**

- Grids and channel rows obey finite parent width; constrain the container instead of widening the form into horizontal scrolling.
###block_orange_end

- Date/time, colour, shortcut, search, tag, pagination, rating, skeleton, stepper, navigation and form helpers all expose explicit setters and state signals, with no binding expressions.
- `SearchBox::SetPlaceholder` / `GetPlaceholder` delegate to the inner editor; the composite shrinks its input area to the assigned width while keeping submit and clear buttons inside its own bounds.
###chapter: InfoBar / Notification | Messages and close interaction

###block_green_start
**Recommended**

- Call `ShowMessage` before showing content; keep or disable closable explicitly for the host workflow.
###block_green_end

###block_orange_start
**Warning**

- The close glyph closes on mouse-down; there is no separate pressed state, only transparent-to-deepened hover.
###block_orange_end

- Both start hidden and reveal content plus the optional close glyph only after `ShowMessage`; the control owns that glyph and never adds a second outer close button.
###chapter: Breadcrumb | Filesystem-agnostic path address bar

###block_green_start
**Recommended**

- Use `SetPathCodec` to map any path language to segments; a filesystem is only one possible validator/codec.
###block_green_end

###block_orange_start
**Warning**

- Segment clicks navigate; only the blank trailing region begins editing, and the first edit must expose the full path.
###block_orange_end

###block_red_start
**Error**

- Never hard-wire the address bar to filesystem paths; missing/invalid errors must flow through the public validation hooks.
###block_red_end

- A leading icon/text, path segments, separators, overflow menu and trailing blank edit area are connected to any path language through codec and validator callbacks.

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

###chapter: PathPicker | Path input, Shell picker and drop Flyout

###block_green_start
**Recommended**

- Choose Mode, dialog options, filters and multi-selection explicitly; call `SetAllowEmpty(true)` for business branches that accept blank.
###block_green_end

###block_orange_start
**Warning**

- Validation distinguishes Empty/InvalidCharacters/NotFound/TypeMismatch/IoError with specific text; input debounces 300 ms, programmatic/Shell changes validate immediately.
###block_orange_end

###block_red_start
**Error**

- The Shell owner must be the main window; hide the topmost Flyout first and restore it afterwards. Never replace the real Shell chooser with a fake.
###block_red_end

- The composition contains a title, path editor, Shell chooser button, validation text and optional Cancel/Apply; it accepts drops and owns a persistent drop Flyout.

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

###chapter: DatePicker | Three-level date selection, precision and bounds

###block_green_start
**Recommended**

- Set SelectionPrecision and date bounds first; typical use only reads the date and connects DateChanged.
###block_green_end

###block_orange_start
**Warning**

- Day/month/year and year-input layers clip and transition independently; outgoing layers disable hit-testing.
###block_orange_end

###block_red_start
**Error**

- Never validate only visible text; boundary months/years must be rejected by both selection and commit paths.
###block_red_end

- The default button opens day/month/year layers; headings drill down, previous/next navigate and the year header opens numeric input.
- `SelectionPrecision` controls year/month/day commit granularity, while `SetDateLimits` constrains years, months, days and page navigation together.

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

###chapter: TimePicker | Time selection with preview and granularity

###block_green_start
**Recommended**

- Choose Hour/Minute/Second precision and min/max time; invalid fields enter error state and Apply disables.
###block_green_end

###block_orange_start
**Warning**

- Invalid drafts preview an explicit invalid-time state; fixing input restores validity immediately, never pretending the old value committed.
###block_orange_end

- The default button opens a Flyout with a large preview and hour/minute/second fields; Now, Cancel and Apply share one equal bottom row.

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

###chapter: ColorPicker / TagInput | Colour and tag input

###block_green_start
**Recommended**

- Use ColorPicker swatches/HEX/channels for colour and the TagInput grid for tags; observe explicit value signals.
###block_green_end

###block_orange_start
**Warning**

- Both must measure within finite parent width and must not expand the form or scroll area on X.
###block_orange_end

- `ColorPicker` swatches, HEX/channel rows and the `TagInput` grid obey finite parent width and never widen a form into horizontal scrolling.
###chapter: TextEdit / CodeEditor | Scrolling and syntax colours for text editors

###block_green_start
**Recommended**

- Reuse TextEdit/CodeEditor for multiline editing and code display; hand wheel scrolling to an outer ScrollViewer at the boundary.
###block_green_end

###block_orange_start
**Warning**

- Current line and selection must stay visibly distinct, syntax colours must follow theme changes, and code must not be painted one flat blue.
###block_orange_end

- TextEdit hands the wheel to an outer viewer at its scroll boundary; CodeEditor separates keywords, strings, numbers, comments, current line and selection.
###chapter: Professional data and document controls | LogViewer, Hex, JSON, Markdown, Docking and more

###block_green_start
**Recommended**

- Include `ZufyUIProfessional.h` and choose only the needed LogViewer, CodeEditor, Hex/JsonViewer, Markdown, ImageViewer, Dock, Ribbon or Diagram.
###block_green_end

###block_red_start
**Error**

- PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are outside the official API; FileExplorer is a separately planned extension.
###block_red_end

- `ZufyUIProfessional.h` supplies log, code, terminal, hex, JSON, Markdown, image, docking, Ribbon, diagram and WebView2 host adapters; private composite controls stay out of the main library.
###chapter: MarkdownView / DiagramCanvas | Lightweight markup and node diagrams

###block_green_start
**Recommended**

- Update MarkdownView through its text setter; tune DiagramCanvas node text with padding/alignment APIs.
###block_green_end

###block_orange_start
**Warning**

- Inline code is syntax-coloured only; embedding a read-only selectable control remains deferred.
###block_orange_end

- MarkdownView parses common inline/block syntax and fenced code; DiagramCanvas exposes node text padding and alignment APIs.

```cpp
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
```

###chapter: DrawSurface | Imperative layers and visual states

###block_green_start
**Recommended**

- Create layers only through C++ structs/Add methods; drive visual state and attach InputLayers for interaction.
###block_green_end

###block_orange_start
**Warning**

- Paint and hit testing must share one shape, local DIP coordinates and state progress.
###block_orange_end

- C++ `Add*` calls create layers; each owns `VisualState` fills and paint/hit testing share one geometry.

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

###chapter: VectorGeometry | Normalized SVG paths and geometry operations

###block_green_start
**Recommended**

- Treat VectorGeometry as a scalable vector image resource: parse SVG path data, normalize coordinates, then query geometry/length.
###block_green_end

###block_orange_start
**Warning**

- It carries no UI structure or control logic; never treat path data as a declarative UI description.
###block_orange_end

- `ZufyUIVector.h` provides SVG path-data parsing, normalized paths, geometry combinations and length queries as vector image resources, never a UI tree.

###chapter: DSL | Fluent construction (ZufyUIDsl.h, v1.19.4; extended in v1.20.0)

> This chapter starts with copy-ready examples, then gives the API summary. `ZufyUIDsl.h` is an optional layer and changes no control tree; when a name is uncertain, use the header and this chapter — do not guess from Qt habits.

###chapter: Minimal runnable example

```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZufyUIDsl.h"

using namespace ZufyUI;
using namespace ZufyUI::dsl;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    auto nameBox = ZTxt().placeholder(L"Type here...");
    auto greeting = ZLbl(L"Hello, waiting...");
    auto greetBtn = ZBtn(L"Greet");

    auto root = ZCol(
        ZRow(ZLbl(L"Your name:"), nameBox).spacing(12),
        greeting.vWeight(1),
        ZRow(greetBtn).spacing(12)
    ).spacing(10).margin(Thickness(20));

    greetBtn.on<&Button::Clicked>([nameBox, greeting] {
        auto name = nameBox->GetText();
        greeting->SetText(name.empty() ? L"Hello, stranger." : L"Hello, " + name + L"!");
    });

    return ZApp().title(L"ZufyUI DSL example").size(760, 520).root(root).run();
}
```

- `ZTxt()` / `ZLbl()` / `ZBtn()` return **handles to already-created controls**; `nameBox` is not an empty shell.
- You do not need to write `Ref<TextBox>()` first and wait for it to become a control.
- `ZApp().run()` already does `Create → apply options → Show → Run`; do not call `win->Show()` again.
- If the project uses a precompiled header, put `#include "pch.h"` first; that is project configuration, not a ZufyUI API.

###block_green_start
**Recommended**

Inline when possible: `ZRow(ZLbl(L"Name"), ZTxt().placeholder(L"..."))`. Keep `auto nameBox = ZTxt()` only when you need to read or modify that control later; do not use an empty `Ref<T>()` as a placeholder.
###block_green_end

###chapter: Variables, handles and `Ref<T>`

- `auto nameBox = ZTxt();` returns `Ref<TextBox>` holding a real `std::shared_ptr<TextBox>`; `auto` hides the type, and normal use never needs to spell `Ref`.
- `Ref<T>()` is an **empty handle**, not a factory: it creates no control, `ZRow` / `ZCol` ignore it, and dereferencing it gives a null pointer. Normal UI code does not need it.
- Only use a default-constructed `Ref` for a class member assigned later or for an explicitly nullable reference; even then `std::shared_ptr<T>` with a member initializer is usually clearer.
- If you do not want the `Ref` fluent sugar, DSL containers also accept `shared_ptr`; use the core `Connect` for events:

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"Type here...");

auto root = ZCol(
    ZRow(ZLbl(L"Your name:"), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- Class-member example (do not treat an empty Ref as ordinary construction):

```cpp
dsl::Ref<Label> status_;          // empty handle; wait for assignment
status_ = dsl::ZLbl(L"Ready");    // now points at a real control
```

###chapter: Event binding

- The DSL form is a signal member pointer: `.on<&Button::Clicked>(...)`, `.on<&ToggleSwitch::Toggled>(...)`.
- The core signal form also works: `btn->Connect(btn->Clicked, ...)`.
- There is no `Button::OnClicked` and no chained `.On(...)`. `Button::Clicked` is legal only in a member-pointer position such as `.on<&Button::Clicked>`.

###chapter: Two ways to use `WindowApp`

Chain directly into `.run()`:

```cpp
return ZApp()
    .title(L"ZufyUI DSL example")
    .size(760, 520)
    .root(ZCol(ZLbl(L"Hello")))
    .run();
```

To keep the builder, construct it first and call methods as statements:

```cpp
WindowApp app = ZApp();
app.title(L"ZufyUI DSL example");
app.size(760, 520);
app.root(ZCol(ZLbl(L"Hello")));
return app.run();
```

Do not write `auto app = ZApp().title(...)`: chain methods return `WindowApp&`, and `WindowApp` has a deleted copy constructor, so that fails to compile. `WindowApp` is movable but not copyable; chain directly into `.run()`, or start with `WindowApp app = ZApp();`.

###chapter: Common mistakes

| Wrong | Correct | Why |
|---|---|---|
| `ZufyUI::Dsl` | `ZufyUI::dsl` | the namespace is lowercase `dsl` |
| `Col(...)` / `Row(...)` | `ZCol(...)` / `ZRow(...)` | short factories use the `Z` prefix |
| `Ref<TextBox>()` | `ZTxt()` | a default Ref is an empty handle, not a factory |
| `SetPlaceholderText(...)` | `SetPlaceholder(...)` / `.placeholder(...)` | the actual API name differs |
| `ToggleSwitch(L"switch")` | `ZToggle(true)` plus a separate `ZLbl` | `ZToggle` takes only a bool, no label |
| `Button::OnClicked` / `.On(...)` | `.on<&Button::Clicked>(...)` or `Connect` | ZufyUI uses signals/slots |
| `auto app = ZApp().title(...)` | chain into `.run()`, or `WindowApp app = ZApp()` | chaining returns an lvalue reference and copying is deleted |
| `ZApp().root(Col(...))` | `ZApp().root(ZCol(...))` | root needs `Ref<Layout>`; the factory is `ZCol` |

> Using both `using namespace ZufyUI;` and `using namespace ZufyUI::dsl;` is allowed: every short factory has the `Z` prefix, so it does not collide with class names.

###chapter: API summary

```cpp
// header: ZufyUIDsl.h (optional, non-intrusive; changes no existing control)
namespace ZufyUI::dsl {
template<class T> class Ref {                      // wraps shared_ptr<T>
    T* operator->() const;   std::shared_ptr<T> shared() const;
    operator std::shared_ptr<T>() const;           // usable with AddChild/SetContent
    template<class C, class R, class...A0, class...A>
    Ref& with(R(C::*fn)(A0...), A&&... a);         // generic setter forwarding (incl. inherited setters)
    template<class F> Ref& apply(F&& f);           // escape hatch: multi-step/conditional logic via lambda
    template<class Sig, class F> Ref& on(Sig& sig, F&& f);
    template<auto SigMem, class F> Ref& on(F&& f);
    template<class...C> Ref& add(C&&... c);        // add children (dispatches on the container's real API)
    Ref& cell(int row, int col, child, int rowSpan=1, int colSpan=1);   // GridLayout only
    Ref& width(float); Ref& height(float); Ref& size(float,float); Ref& margin(Thickness);
    Ref& minWidth(float); Ref& minHeight(float); Ref& maxWidth(float); Ref& maxHeight(float);
    Ref& minSize(float,float); Ref& maxSize(float,float);
    Ref& weight(float h,float v); Ref& hWeight(float); Ref& vWeight(float);
    Ref& fill(bool w=true,bool h=true); Ref& visible(bool=true); Ref& enabled(bool=true);
    Ref& tooltip(const std::wstring&); Ref& cache(bool=true); Ref& bleed(float);
    Ref& clipRect(const Rect&); Ref& noClip(); Ref& cursor(HCURSOR);
    Ref& dropTarget(bool=true); Ref& contextMenuEnabled(bool=true); Ref& accessible(const std::wstring&);
    // SFINAE-gated sugar: exists only when the control has that method
    Ref& spacing(float); Ref& spacing(float,float); Ref& padding(const Thickness&);
    Ref& background(Color); Ref& textColor(Color); Ref& align(Alignment, Alignment);
    Ref& text(const std::wstring&); Ref& checked(bool=true); Ref& value(float);
    Ref& placeholder(const std::wstring&); Ref& image(std::shared_ptr<Image>); Ref& imageFit(bool=true);
    Ref& items({...}); Ref& rows(int); Ref& cols(int); Ref& header(int, const std::wstring&);
    Ref& cell(int row, int col, const std::wstring&);   // TableView cell
    Ref& root(const std::wstring&); Ref& separator(); Ref& submenu(const std::wstring&, Menu);
};
template<class T, class...A> Ref<T> ZMake(A&&... a);          // generic factory
template<class T> Ref<T> ZWrap(std::shared_ptr<T> p);         // wrap an existing shared_ptr into the chain
Ref<ColumnBox> ZCol(children...);   Ref<RowBox> ZRow(...);
Ref<GridLayout> ZGrid(children...);                          // also accepts ZCell(row,col,child)
CellSpec ZCell(int row, int col, child, int rowSpan=1, int colSpan=1);
using Align = GridLayout::Alignment;                        // used by Ref::align
// short factories all use a Z prefix: ZLbl ZBtn ZTxt ZEdit ZCombo ZCheck ZRadio ZToggle
//   ZSlider ZNum ZProgress ZRing ZScroll ZSplit ZTabs ZList ZTable ZTree
//   ZBar ZLine ZPie ZCard ZExpander ZPages ZPage ZMenu ZSettings
//   ZMenuBar ZStatusBar ZRadioGroup ZScrollBar ZGlyph
// This also avoids collisions with class names; no extra aliases are needed.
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
    template<auto SigMem, class F> WindowApp& on(F&& f);      // e.g. on<&Window::Closed>
    Window& window();   int run();                 // run(): Create -> apply config -> Show() -> Run()
};
WindowApp ZApp();
}
```
- Usage: `using namespace ZufyUI::dsl;` then `ZRow(ZBtn(L"OK").size(100,36).on<&Button::Clicked>([]{...}), ...)`. Every short factory uses a `Z` prefix, so combining it with `using namespace ZufyUI;` no longer collides with class names.
- **`add()` dispatches on the container's real API**: `ColumnBox`/`RowBox`/`Label` → `AddChild`; `PageHost` → `AddPage` (non-`Page` arguments are skipped); `GridLayout` needs coordinates, so use `.cell(row,col,child[,rowSpan,colSpan])` or `dsl::ZCell(...)`. Null children (`nullptr` / empty `Ref`) are always ignored — no null dereference.
- **ZGrid coordinates**: `ZGrid(ZCell(1,2,ZLbl(L"x")), ZCell(0,0,btn,1,2))` places cells explicitly; bare children are still accepted (old behaviour: `(i,0)` in order), so existing code is unaffected.
- **Window builder**: `dsl::ZApp()` → `WindowApp` (chain `size/title/resizable/corner/backdrop/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar/fullscreen/displayAffinity/root/titleBar/menuBar/statusBar/hidden`; signals via `on<&Window::Closed>(...)`). `root()` accepts **any `Layout` subclass** (`ZCol`/`ZRow`/`ZGrid`), and `titleBar/menuBar/statusBar` take a `Ref<T>` directly.
- **Per-control sugar** (**SFINAE-gated**: exists only when the control has the method): `text/checked/value/placeholder/padding(float and Thickness)/category/series/slice/item/menu/separator/submenu/items/rows/cols/header/cell/root(s)/background/textColor/spacing(f and h,v)/align/image/imageFit`; extra short factories: `ZPage()`/`ZMenu()`/`ZSettings()`/`ZRadioGroup()`/`ZScrollBar()`/`ZGlyph()`.

###block_red_start
**Pitfall**

- `with(&T::Setter, args...)` takes a **member function pointer**; overloaded setters need `static_cast<...>(&T::SetX)`. A function with **default arguments** can't be used with `with` (the pointer carries every parameter → "too few arguments"); since **v1.22.0** such functions are split into **non-defaulted overloads** (e.g. `TreeView::SetCheckable(bool)` / `SetCheckableShallow(bool)`, `ListView::AddItem(text)` / `AddItemWidget(shared_ptr<Label>)`, `RadioGroup::AddItem` / `AddItemSelected`, `Menu::AddCheckItem` / `AddCheckItemCb` / `AddCheckItemRadio`).
- anything `with` can't express (multi-step, conditional, needs iteration) goes through `apply(lambda)` so the chain doesn't break. It also silences a conversion warning: `.with(&TextBox::SetWidth, 220)` passes an `int` and trips `C4244` — prefer `.width(220.0f)`.
- `Window::Create` **does not show the window** (the app decides when) — `WindowApp::run()` therefore calls `Show()`; use `.hidden()` to start hidden. `WindowApp` is movable but not copyable. `Window::Run()` returns `void`; `Window` has no public `SetContent`, so set the root via `root(...)`.
- `Image` is **not** a `UIElement` (it is a resource object), so there is no `Ref<Image>` factory — use `.image(Image::FromFile(...)).imageFit(true)` on a `Label`.
- `Ref<T>()` is an empty handle, not a factory; it never becomes a control and containers ignore it. Use `ZTxt()` / `ZLbl()` / `ZBtn()` / `ZMake<T>()` for normal UI.
- Bind events with `.on<&Button::Clicked>(...)` or the core `Connect`; there is no `OnClicked` / `OnToggled` / `.On(...)`.
- `auto app = ZApp().title(...)` fails because copying is deleted; chain directly into `.run()`, or start with `WindowApp app = ZApp();` and call methods as statements.
- The namespace is lowercase `ZufyUI::dsl`, and short factories are `ZCol` / `ZRow` / `ZLbl` / `ZBtn` / `ZTxt`; not `ZufyUI::Dsl` / `Col` / `Row`.
###block_red_end

###chapter: Accessibility (UIA)


###block_green_start
**Recommended**

- Give every interactive element an accessible name and stable automation id; actions recheck visibility/enabled/lifetime.
###block_green_end

###block_orange_start
**Warning**

- A Window can only be created on an STA UI thread. `ProviderOptions_UseComThreading` makes external STA/MTA calls marshal through COM back to that STA. Nested message-loop reentry also stays on the same UI thread; do not make the provider depend on arbitrary RPC threads accessing UIElement directly.
###block_orange_end

- The UI Automation provider is implemented in core `core/WindowAccessibility.inl`; element APIs are in the "Element base" chapter.
- Window APIs: `SetAccessibilityEnabled(bool)` (on by default), `FocusElement`, `GetFocused/Hovered/PressedElement`.

###block_red_start
**Pitfall**

- the library stores no history and does no file I/O; the provider reflects only the current frame. `WM_GETOBJECT` is handled only when enabled.
###block_red_end

###chapter: FrameStats performance snapshot (v2.3.2)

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
- `deltaTimeMs` is the clamped animation step; `frameIntervalMs` is the unclamped wall-clock interval between `AdvanceFrame` calls.
- `advanceMs` covers layout/animation/collection, `cacheMs` the cache pre-pass, `composeMs` the swap-chain target `BeginDraw → EndDraw`, `presentMs` includes blocking waits, and `frameMs` is the full `RenderFrame` wall time.
- Compatibility field `renderMs = cacheMs + composeMs` and no longer includes Present wait. All counts are current-frame snapshots; `visibleCount` is never accumulated across frames.
- `DumpFrameStats()` prints `interval / dt / advance / render / cache / compose / present / frameWall` plus element counts.

###chapter: Debug / automation channel


###block_green_start
**Recommended**

- Enable external inspection explicitly with `SetDebugEnabled(true)` and report failures through Error/log signals.
###block_green_end

###block_orange_start
**Warning**

- The debug channel is off by default and does no file IO; never treat it as production telemetry or a security boundary.
###block_orange_end

```cpp
inline void SetDebugEnabled(bool);   inline bool IsDebugEnabled();
```
- Off by default. When on, the target window handles `WM_COPYDATA` (`dwData` = command id; reply `0x5A554631`) and returns current-frame info only (no file I/O).

| Cmd | Action | Cmd | Action |
|---|---|---|---|
| 1 | Ping | 12 | ClearHighlight |
| 2 | ListWindows | 13 | GetErrors (unified log E/W/I/D, ≤500) |
| 3 | GetFrameStats | 14 | ClearErrors |
| 4 | GetElementTree | 15/16/17 | TopN repaint/layout/cache (`all` = all) |
| 5 | ForceRepaint | 18 | TopN draw |
| 6 | SetElementText("id\ttext") | 19 | ResetCounters |
| 7 | InvokeElement | 20 | SetVisible("id\t0/1") |
| 8 | FocusElement | 21 | SetMargin("id\tx\ty") |
| 9 | GetElementInfo | 22 | SetHighlightColor("RRGGBB") |
| 10 | GetElementAt("x,y" screen→AutomationId) | | |
| 11 | Highlight(id) | 23 | GetTheme (theme name + AARRGGBB per role) |

- Unified log: `detail::Log(level, tag, msg)` / `LogWarning/LogInfo/DebugLog` / `RecordError` (→ E level + fires `UIZSignals::Error`).

###block_red_start
**Pitfall**

- send commands with a timeout (`SendMessageTimeout` without `SMTO_BLOCK`), or the debugger hangs when the target is busy. `ZUFYUI_DEBUG` is a **compile-time** switch (logging); `SetDebugEnabled` is a **runtime** switch (channel/stats) — do not conflate.
###block_red_end
