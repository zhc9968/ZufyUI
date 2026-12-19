# ZufyUI API Reference

> This document covers the entire public API of the ZufyUI framework, **organized by usage category** (not by code/header order).
> Companion reading: [Project README & build](https://github.com/zhc9968/ZufyUI/blob/master/README.en.md).

> **How to read**: this is not just a signature list — each class first explains overall behavior, then each method's side effects, defaults and pitfalls. **You can use it correctly without reading the source.**

> **Two markers used throughout**:
> - **`Pitfall`**: real traps / counter-intuitive behavior — read these first.
> - **`Version`**: the release in which the API or its semantics changed notably (`added`/`changed`/`deprecated`). Current release is **v{{ZUFYUI_VERSION}}**.

###chapter: Conventions | Namespaces, units, lifetime, version & pitfall notation

## Colours and markers

- **Red block**: `Pitfall` — real traps, counter-intuitive behaviour, and usage that can crash/UAF/race. Read these first.
- **Orange block**: `Note` — contracts such as threading, lifetime and paint order. Not necessarily an error, but violating them usually leads to one.
- **Green block**: `Recommended` — preferred usage, ownership models and best practices.
- Plain bullets are ordinary semantics, defaults or version changes; they are not automatically risk-free.

## Namespaces and headers

- Everything is in `namespace ZufyUI`.
- Headers are **layered by usage**:
  - `ZufyUI.h`: core — types / signals / fonts / element base / layout / menus / window.
  - `ZufyUIAcrylic.h`: hand-written DComp composition effects + the official acrylic/mica recipes (included by `ZufyUI.h`).
  - `ZufyUIWidgets.h`: basic controls (Label/Button/TextBox/TextEdit/ComboBox/…/ScrollViewer/TabView/icons), includes `ZufyUI.h`.
  - `ZDataViewer.h`: data views (ListView/TableView/TreeView), depends on the two above.
  - `ZufyUICharts.h`: **charts (BarChart/LineChart/PieChart)**, depends on `ZufyUI.h`.
  - `ZufyUIImages.h`: `Image` / `ImageManager` (image loading and device cache).
  - `ZufyUIIcons.h`: the `FontIcon` glyph control (the `Icon` enum itself lives in `ZufyUIWidgets.h`).
  - `ZufyUIWindowTool.h`: window extras (title bar / MessageBox / tray / system dialogs / accessibility provider / debug channel); **since v1.20.0 it includes `ZufyUIWidgets.h` itself**, so it can be included on its own; it includes `ZufyUIHwndView.h` at the end.
  - `ZufyUIHwndView.h`: native HWND host `HwndView` (WebView2 / camera / third-party / out-of-process windows).
  - `ZufyUIDragDrop.h`: drag & drop (included at the end of `ZufyUI.h`).
  - `ZufyUIInput.h`: `HitShape` geometry/alpha-mask hit testing and `InputLayers` routing.
  - `ZufyUIProfessional.h`: `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, docking, Ribbon, `DiagramCanvas` and the WebView host adapter on top of `DataGrid`.
  - `ZufyUIDraw.h`: imperative multi-layer `DrawSurface`; `ZufyUIVector.h`: compact normalized vector path `VectorGeometry`.
  - `ZufyUIDsl.h`: optional **fluent construction DSL** (purely additive; changes no existing control).
- All are **header-only**; `#pragma comment(lib, ...)` auto-links `d2d1 / dwrite / dwmapi / imm32 / winmm`.
- **Source encoding**: `.h` / `.cpp` files containing non-ASCII (e.g. Chinese) must be saved as **UTF-8 with BOM** (otherwise MSVC decodes them with the local code page and reports `C2143/C2259/C2888/C4819`); `.md` / `.tex` are saved as **UTF-8 without BOM**. For a BOM-free / ASCII-only copy, use `tools/export_ascii.py` (output `dist/ascii`, not committed; see the README's "ASCII-only export").

## Units

- All coordinates and sizes are **DIP** (device-independent pixels), not physical pixels.
- The framework snaps to the physical pixel grid via `Snap()` before drawing; you do **not** do DPI math yourself.
- Mouse event coordinates are DIP too. Screen coordinates only appear in system APIs (`Create`, `ShowAt`, `FileDialog`).

###block_red_start
**Pitfall**

###block_red_end

## Object model & lifetime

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

## Signals & events

- Bind with `Connect(signal, slot)`, returns a `Connection`, auto-disconnected when the host element is destroyed.
- The slot may be any callable (lambda / function pointer / `std::function`).

###block_red_start
**Pitfall**

- do not connect a lambda that captures the host's own `shared_ptr` by value to the host's own signal — reference cycle, the whole subtree leaks. See the "Events & Signals" chapter.
###block_red_end

## Defaults

- Every control has `inline static` `Default*` fields (e.g. `Button::DefaultSize`).
- `static SetDefault*()` affects **only instances created afterwards**; instance setters affect only that instance.

###block_red_start
**Pitfall**

- static defaults are **process-global**; for different looks across windows, set before creating, or use per-instance setters.
###block_red_end

## Three cross-cutting concepts (all controls)

- **Enabled/disabled**: `UIElement::SetEnabled(false)` makes the element and subtree non-interactive (mouse/keyboard blocked); controls decide graying via `IsEffectivelyEnabled()`. **Disabled does not change layout** (still occupies space). `SetEnabled(false)` ≠ `SetVisible(false)`.
- **Focus**: an element can take keyboard focus only when it is mounted, its whole ancestor chain is visible, `IsEffectivelyEnabled()` is true, and `IsFocusable()` is true. Tab traversal moves focus; the focus ring shows only when focus comes from Tab, not mouse. Hiding or disabling a subtree immediately releases focus inside it, and focus requests for unavailable elements are rejected.
- **Offscreen cache**: see the "Element base" chapter. On by default; turn it off with `SetUseCache(false)` for frequently-animating / many-instance controls to save VRAM.

###chapter: Quick start | Minimal program, structure, reading path

## Minimal program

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

## Event loop & threading

- `Application::Run()` runs the single message loop; **all windows/controls must be created and touched on the same UI thread**.
- To touch UI from a worker: use a signal's `ConnectionThread::UIThread`, or `detail::PostToUIThread`.

## Structure (outer → inner)

`Application` (process) → `Window` (top-level, optionally owned/modal) → root `Layout` (default `ColumnBox`) → containers (`Card`/`PageHost`/`TabView`/`ScrollViewer`/data views/…) → controls.
Overlays (menus/dropdowns/tooltips/system dialogs) use separate windows or a global overlay — not the root tree.

## Suggested reading path

1. This chapter + "Conventions" (DIP / shared_ptr / signals / defaults).
2. UI: "Layout" + "Element base" + "Basic controls".
3. Data UI: "Data views".
4. Charts: "Charts".
5. Window extras (title bar/tray/dialogs/accessibility/debug): the matching chapter.

###chapter: Basic types | Color, Rect, Thickness, Size

## Color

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

## Rect

```cpp
struct Rect {
    float x, y, width, height;
    Rect(float x=0, float y=0, float w=0, float h=0);
    bool Contains(float px, float py) const;   // half-open: x<=px<x+w
    D2D1_RECT_F ToD2D() const;
};
```
- `Contains` is **half-open [left,right)**; hit-testing relies on it.

## Thickness

```cpp
struct Thickness { float left, top, right, bottom; Thickness(float l=0,float t=0,float r=0,float b=0); };
```

## Size

```cpp
struct Size { float width, height; Size(float w=0, float h=0); };
```

###chapter: Events & Signals | ZSignal, Connection, cross-thread

## When to use signals

- Built-in `ZSignal` for control notifications (click, selection, value change).
- Custom controls: declare your own `ZSignal<...>` members and `Fire` them.

## ConnectionThread

```cpp
enum class ConnectionThread { CurrentThread, NewThread, UIThread };
```
- `CurrentThread` (default): slot runs synchronously on the firing thread.
- `NewThread`: **spawns a detached thread per Fire** — do not touch UI inside; a running slot cannot be cancelled midway; **not suitable for high-frequency signals** — use `UIThread` or your own pool instead.
- `UIThread`: posts the slot to the UI thread (the correct way to update UI from workers); queued tasks check liveness and skip after `disconnect` / receiver destruction.

###block_red_start
**Pitfall**

- `Fire` should run on the UI thread by default; firing from a worker with `CurrentThread` slots runs UI slots on that worker — that is a caller contract violation. For cross-thread firing, use `UIThread` slots or guarantee subscriber lifetime yourself.
- `NewThread` + a raw `this` capture + a receiver that may die early = UAF; use `ConnectWeak` to keep it alive, or `UIThread`.
###block_red_end

- **`Version`**: cross-thread/locking semantics hardened in `v1.15.0`; queued tasks gained liveness checks in `v1.24.0`.

## Connection (Qt-style passive handle)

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

## ConnectionGroup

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

## ZSignal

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
- an exception thrown by a slot propagates out of `Fire`; later slots do not run. Avoid throwing from signal slots.
###block_red_end

- **`Version`**: `v1.18.0` adds a RAII guard so a throwing slot still restores reentrancy depth and releases the snapshot; non-movable since `v1.24.0`.

## Receiver context and ConnectWeak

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

## Async tasks / RunAsync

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

## ViewCore / virtual view scaffolding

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

## Global signals UIZSignals

```cpp
namespace UIZSignals {
    inline ZSignal<Window*, ID2D1RenderTarget*> DrawOverlay;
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

###block_red_start
**Pitfall**

- `DrawOverlay` carries a `Window*`; subscribers **must** filter by `GetWindow()`, or window A's overlay draws onto window B (classic multi-window cross-talk).
###block_red_end

###chapter: Fonts & Icons | FontSpec, FontManager, Icon

## FontSpec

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

## FontManager (singleton, text-layout cache)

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

## Icon (font glyphs)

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

###chapter: Element base | UIElement (layout props, cache, events, accessibility, debug)

## Layout properties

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
- `GetDesiredSize()` is the result of the last `Measure`; may be stale right after changing content.
###block_red_end

- **`Version`**: `SetStretchWeights`/`GetDefault*` existed since the first release; **actual leftover distribution by explicit weights = `v1.17.0`**.

## Drawing / children / clipping / cache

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

## Visibility / enabled / tooltip / cursor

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

## Context menu / drag regions / layout participation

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

## Event virtuals & element signals

```cpp
virtual UIElement* HitTest(float x, float y);
virtual void OnMouseEnter/Leave/Move/Down/Up(...);  virtual bool OnContextMenu(float,float);
virtual void OnKeyDown/Up(WPARAM,LPARAM);  virtual void OnChar(wchar_t);
virtual void OnFocus()/OnBlur();
virtual void UpdateAnimation(float dt);  virtual bool HasActiveAnimation() const;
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

###block_red_start
**Pitfall**

- animated controls must make `HasActiveAnimation()` correct, or the frame loop stops and the animation freezes.
- a multi-line editor must return true from `AcceptsTab()` to consume Tab for indent; otherwise Tab moves focus.
###block_red_end

- **`Version`**: `AcceptsTab()` = `v1.18.0`.

## Accessibility (UIA) — v1.17.0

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

## Fonts (element-level)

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

## Shadow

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

## Debug counters (per element)

`DebugMeasureCount/ArrangeCount/RepaintCount/DrawCount/CacheValid/CacheBytes/MeasureMs/ArrangeMs/DrawMs/AnimationProgress/ResetCounters`, etc. — **`Version`**: `v1.17.0`, used by the debug channel Top-N.

###chapter: Layout system | Layout, ColumnBox, RowBox, GridLayout, Card, Page, PageHost

## Layout (base)

```cpp
class Layout : public UIElement { bool UseCache() const override { return false; } };
```
- Layout containers **never cache**.

## ColumnBox (vertical) / RowBox (horizontal)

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

## GridLayout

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

## LayoutHost / Card / Page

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

## PageHost (page host / transitions)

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

## TabView

See the "Containers & Scrolling / Tabs" chapter.

###chapter: Window | Window (create, show, backdrop, title bar, taskbar, DPI, frame rate)

## Nested public types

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

## Static configuration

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

## Render driver (v1.27.0)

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

## Creation / lifecycle

```cpp
bool Create(int w, int h, const std::wstring& title, int x=CW_USEDEFAULT, int y=CW_USEDEFAULT);
bool IsValid() const;  HWND GetHwnd() const;  int GetId() const;
void Show(); void ShowNoActivate(); void Hide(); void Raise(); void Close();
void Run();  int RunModal(Window* owner = nullptr);
void SetInputBlocked(bool);  bool IsInputBlocked() const;
std::unique_lock<std::recursive_mutex> LockRender();  void RenderNowSync();
void SetNonBlockingPresent(bool);   bool GetNonBlockingPresent() const;
void SetDisplayFramePacing(bool);   bool GetDisplayFramePacing() const;
double GetDisplayRefreshHz() const;
enum class PresentationState { Hidden, Opening, Open, Closing, Closed };
void SetTransitionDurations(int enterMs, int exitMs);
PresentationState GetPresentationState() const;  float GetPresentationProgress() const;  bool IsTransitionActive() const;
inline static std::function<void(Window&)> DefaultWindowSetup;
```
- `SetNonBlockingPresent` / `SetDisplayFramePacing` are off by default and on for menus by default; pacing is effective only with nonblocking Present. `GetDisplayRefreshHz()` returns the current monitor refresh rate (60 when unknown).

###block_red_start
**Pitfall**

- `Create` does **not** auto-`Show` (since v1.8.0). `RunModal` disables the owner (`EnableWindow(FALSE)`) and deliberately does **not** use `IsDialogMessage`.
###block_red_end

## Window privacy and borderless fullscreen (v2.0.1)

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


## Temporary key handlers (v1.25.0)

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

## Three ways to create a window (which to pick)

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

## Ownership / multi-window / size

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

## Root content / capture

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

## Appearance / backdrop

```cpp
void SetBackdrop(Backdrop, DWORD tint=0);  Backdrop GetBackdrop() const;
void SetBackgroundColor(Color);
void SetContentOpacity(float opacity);
void SetTitleBarColors(COLORREF caption, COLORREF text, COLORREF border);
void SetResizable(bool);   void SetTitle(const std::wstring&);
void SetIcon(HICON big, HICON small);   void SetAppIcon(HICON big, HICON small);
void SetSuspendAnimationsWhileResizing(bool);   bool GetSuspendAnimationsWhileResizing() const;
```
- `SetIcon` sets this window's native icon and syncs the current custom title bar; `SetAppIcon` additionally updates the window-class icon for the taskbar/native frame. Both require `Create` first.
- Backdrop is **hand-rolled** (Acrylic = host backdrop + effect chain; Mica = cached wallpaper layer). Change params via `SetBackgroundParams` or `UIZSignals::ReloadAcrylic`.
- Window corners are no longer a public API: Windows 10 keeps square corners to preserve DWM border/shadow, Windows 11 follows system rounding. Call Win32 DWM APIs yourself if you need custom corners, and handle Win10/Snap border/shadow risks yourself.
- **`Version`**: four-layer params `v1.8.1`; `SetContentOpacity` `v1.9.6`.

## Custom title bar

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

## Taskbar / thumbnails / jump list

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

## DPI

- Per-Monitor-v2 awareness set at static init (fallback `SetProcessDPIAware`).
- `WM_DPICHANGED` rebuilds the whole render chain and clears all caches.

###block_red_start
**Pitfall**

- element caches clear on DPI change, but child layout needs **no** manual re-measure.
###block_red_end

## Accessibility / signals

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

## Popup window behavior (v1.27.3)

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

## Label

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

## Button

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

## TextBox (single-line)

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

## TextEdit (multi-line editor / viewer) — v1.18.0

```cpp
enum class WrapMode { NoWrap, WidgetWidth };
ZSignal<const std::wstring&> TextChanged;   ZSignal<int,int> CursorPositionChanged;  ZSignal<> SelectionChanged;
std::wstring ToPlainText() const;  void SetPlainText(const std::wstring&);   // clears undo
void AppendPlainText(...);  void InsertPlainText(...);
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

Minimal example:
```cpp
auto edit = std::make_shared<TextEdit>();
edit->SetPlainText(L"hello\nworld");
edit->SetShowLineNumbers(true);
root->AddChild(edit);                 // give it a size or let the layout fill it
```

###block_red_start
**Pitfall**

- changing wrap width **rebuilds every line layout**.
- rich text is **read-only**; line/column APIs are **0-based**.
- because `AcceptsTab` is true, Tab **inserts an indent** (not focus navigation).
###block_red_end

## ComboBox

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

- the dropdown draws on the global `DrawOverlay` and may exceed the control's bounds.
- the popup defaults to a 360 px maximum width; long items ellipsize instead of stretching forever.
- the collapsed control keeps its configured width by default; opt into growth with `SetAutoSizeToContent(true)`.
- `GetSelectedIndex()` is the **filtered/visible** index; `SetItemDisabled` persists by **source** index (v1.15.0).
- `SetSelectedIndex` commits the internal selection, text, and collapsed state before emitting `SelectionChanged`; the callback may replace the data or destroy the control, and execution never touches the old data after it returns. Filtering preserves selection by source index first (stable even for duplicate text); insert/remove adjust the mapping, and automatic selection skips disabled items.
###block_red_end

- **`Version`**: dropdown geometry/state `v1.12.0`; source-index API `v1.15.0`; the dropdown arrow rotates with expansion progress (smoothstep, `v1.19.0`). Since `v1.31.0`, drawing, hover, click and width clamping share one animated geometry rectangle.

###chapter: Selection & input | CheckBox, RadioButton, RadioGroup, ToggleSwitch, Slider, NumberBox

> Several of these emit a "live" signal during the drag and a separate "commit" signal. The static `DrawBox` is shared with data views, so changing its look changes list/table/tree check rows too.

- State/value signals on `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, and `ProgressBar` are synchronous. Their state setters and mouse-down/drag/mouse-up paths check whether a callback destroyed the control and stop further access if so; callers must not assume the control still exists after a synchronous callback.

## CheckBox

```cpp
enum class State { Unchecked, PartiallyChecked, Checked };
ZSignal<bool> Toggled;   ZSignal<State> StateChanged;
void SetChecked(bool);  void SetState(State);  void Toggle();  void SetTriState(bool);
static void DrawBox(...);
```

## RadioButton / RadioGroup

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

## ToggleSwitch

```cpp
ZSignal<bool> Toggled;   void SetOn(bool);  bool IsOn() const;
void SetIndeterminate(bool);   // half-selected appearance
inline static float DefaultAnimationDuration;   // full animation duration (s), default 0.18
```
- Default 50×24.
- Click toggles on **mouse up**; press and drag left/right makes the knob follow the pointer, and release commits based on drag progress >= 0.5. The track colour follows the drag progress.
- **`Version`**: since `v1.21.0` the knob/track/hover animation is **duration-driven ease-in-out**; `v1.26.0` adds WinUI3-style press-drag and changes the default duration to 0.18 s. `SetAnimationSpeed` still means "larger = faster" (converted to a duration multiplier).

## Slider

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

## NumberBox (with internal SpinButton)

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

###chapter: Progress | ProgressBar, ProgressRing

## ProgressBar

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

## ProgressRing

```cpp
void SetValue(float);  void SetIndeterminate(bool);  void SetThickness(float);
bool UseCache() const override { return false; }
```
- **`Version`**: `v1.12.0`; `UseCache=false` `v1.12.2`; NaN/Inf guard `v1.14.0`.

###chapter: Containers & scrolling | ScrollViewer, ScrollBar, SplitView, Drawer, TabView

## ScrollViewer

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

## ScrollBar (standalone, reusable)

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

## SplitView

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
- **Collapse (`v1.21.0`)**: drag the splitter to within `CollapseThreshold` (default 28px) of one side's edge → a translucent accent **overlay plus an arrow pointing in the collapse direction fades in ON TOP OF that pane's content** (the content is *not* changed yet); the pane actually collapses **on mouse release** (its size eases from the current value to 0). Once collapsed, a small button appears at that edge (rounded light grey + arrow pointing in the expand direction + hover easing); clicking it eases that side from 0 to its **minimum limit** (`SetMinFirst/MinSecond`, or back to the pre-collapse ratio if no minimum is set). The whole feature can be turned off with `SetCollapseEnabled(false)`.
- **Full-pane switch (v1.28.0)**: `SwitchToFirst/Second` slides from one fully expanded pane to the other (PageHost-style) even when both panes cannot fit at once; duration/easing are configurable, and the collapse state is committed with `ActivePaneChanged` when the transition finishes.
- When the available space cannot fit `minFirst + minSecond`, the expand button stays visible but is greyed out and non-interactive; it becomes enabled again when enough space returns.

###block_red_start
**Pitfall**

- `Orientation` naming is counter-intuitive (`Vertical` = vertical splitter, horizontal arrangement).
- the overlay is an internal `Overlay` **child element placed last** (the framework draws children in order), which is why it naturally ends up above both panes; do not try to paint such decorations from `SplitView::Draw` (the children would cover them).
###block_red_end

- **`Version`**: `v1.12.0`; NaN/Inf guard `v1.14.0`; collapse + expand button `v1.21.0`.

## Drawer (v1.25.0)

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

## TabView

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

###chapter: Menus & Popups | Menu, MenuItem, MenuWindow, MessageBox

## MenuItem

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

## Menu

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

## MenuWindowBase / MenuWindow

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

###block_red_start
**Pitfall**

- `CloseAll()` destroys HWNDs only; the object `shared_ptr`/`unique_ptr` destructs outside the message handler.
###block_red_end

## MenuBar / StatusBar (v1.19.2)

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

###block_orange_start

## MessageBox / FastButton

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

## ListView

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
- `SetItemHeight` clamps to ≥1; however `TableView::SetRowHeight` / `TreeView::SetRowHeight` do **not** clamp, so 0 breaks row-height math and hit-testing — row height must be > 0.
- `ListView` button mode paints normal, hover and selected rows as inset rounded rectangles, and the Y-axis indicator eases between row centres.
###block_red_end

- **`Version`**: `BeginUpdate` `v1.9.6`; coords `v1.10.0`; virtualization/hide/filter/visible order `v1.15.0`.

## TableView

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

###block_red_start
**Pitfall**

- default `Cell` selection; row/cell metadata **remaps** with insert/remove/sort; hidden columns don't hit-test.
- `SetRowHeight` does not clamp; row height must be > 0, or row-height math and hit-testing break. The per-row `SetRowHeightAt` clamps to ≥8.
###block_red_end

## TreeNode (plain struct)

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

## TreeView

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

## ChartBase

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

## BarChart

```cpp
enum class Orientation { Vertical, Horizontal };   // Horizontal implemented v1.18.0
enum class StackMode { Grouped, Stacked, PercentStacked, Overlapped };
void SetOrientation(Orientation);  void SetStackMode(StackMode);
void SetBarGap(float);  void SetStackBarRatio(float);  void SetGroupGap(float);
void SetCornerRadius(float);  void SetBarOutline(float w, Color=...);
void SetBarColor(int s, int c, Color);  void SetSelectedCategory(int c);
```

## LineChart

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```

## PieChart (standalone UIElement)

```cpp
enum class LabelMode { None, Percent, Value, LabelAndPercent };
ZSignal<int> SliceClicked;
void AddSlice(const std::wstring& label, double value, Color = auto);
void Clear();   int SliceCount() const;
void SetDonut(float ratio);   // 0=pie, 0.5=donut
void SetStartAngle(float deg);   void SetClockwise(bool);   void SetSliceGap(float deg);
void SetLabelMode(LabelMode);   void SetShowLegend(bool);
void SetZoom(float);   float GetZoom() const;   // v1.18.0: wheel zoom 0.4..4
bool OnMouseWheel(float,float) override;         // draw radius and hit-test share zoom_
void SetAnimationEnabled(bool);
```

###block_red_start
**Pitfall**

- `PieChart` default stretch weight is 0 — needs an explicit size or layout weight.
- labels use leader lines — on the right half, text is left-aligned just after the leader end; on the left half, right-aligned just before it.
###block_red_end

###chapter: Window extras | Images, tray, system dialogs, app registration

## Image / ImageManager / ImageDeviceCache

```cpp
class Image { int Width() const; int Height() const; bool IsNull() const; ... };
static std::shared_ptr<Image> Image::FromHBITMAP(HBITMAP, bool premultipliedAlpha = true);
class ImageDeviceCache { /* device bitmaps keyed by render target */ };
```

###block_red_start
**Pitfall**

###block_red_end

## TrayIcon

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

## System dialogs — FileDialog / ColorDialog (v1.16.0)

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- Based on `IFileDialog`/`ChooseColor`; `forceFilesystem=true` forces a filesystem path.

## App registration — AppInfo / RegisterApp

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);    // or Application::Instance().RegisterApp(info)
```
- By default only sets the AUMID (zero file/registry side effects); defining `ZUFYUI_ALLOW_APP_REGISTRATION` writes `%LOCALAPPDATA%\ZufyUI\AppReg\...` and `HKCU\...\AppUserModelId` (so Win10/11 toasts show the app name/icon); auto-cleans on exit.

## Native window host — `HwndView` (v1.23.0)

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
- **`Cross-process risk`**: cross-process `SetParent` is technically legal but not recommended: it couples the input queues (one stuck process can freeze the other), blocks some window messages, can be intermittently unstable, and the target process may not know its window was re-parented. **Prefer same-process**; use cross-process only as a last resort.
- **`Convention`**: for "content goes into composition, no airspace" (web/video) use `CreateExternalVisual` below / WebView2 `CompositionController`.

###block_red_start
**Pitfall**

- the main window is `WS_EX_NOREDIRECTIONBITMAP + DComp`, so **child HWNDs are not composited**; do not use a normal child control. `HwndView` is an **airspace overlay** — always above the window content; in-window dropdowns/tooltips cannot cover it (menus are separate top-level windows and are unaffected).
###block_red_end

## External visual attachment — `Window::CreateExternalVisual` (v1.23.0)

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

###chapter: Drag & Drop, cards | Drag & Drop, Expander, SettingsList (v1.19.0)

> Drag & drop comes from `ZufyUIDragDrop.h` (already included at the end of `ZufyUI.h`). In-app default is MOVE, cross-app is COPY.

```cpp
// ---- drag & drop: payload / events ----
class DragData {                                   // read-only for the drop target
    bool HasText() const;   std::wstring GetText() const;
    bool HasFiles() const;  std::vector<std::wstring> GetFiles() const;
    bool HasFormat(const std::wstring& fmt) const;
    bool GetFormatData(const std::wstring& fmt, std::vector<BYTE>& out) const;
};
struct DragEventArgs { const DragData& data; float x, y; DWORD allowed, effect, keyState; };   // x/y are element-relative DIP

// ---- drag & drop: source side ----
class DragDataBuilder {
    DragDataBuilder& AddText(const std::wstring&);
    DragDataBuilder& AddFile(const std::wstring& path);
    DragDataBuilder& AddFiles(const std::vector<std::wstring>& paths);
    DragDataBuilder& AddCustom(const std::wstring& fmt, const void* bytes, size_t n);
    DragDataBuilder& SetPreferredEffect(DWORD);
};
DWORD Window::BeginDrag(DragDataBuilder&, DWORD allowed = COPY|MOVE|LINK, UIElement* source = nullptr);

// ---- drag & drop: target side (element) ----
void UIElement::SetDropTargetEnabled(bool);   bool IsDropTargetEnabled() const;
DWORD UIElement::GetAllowedDropEffects() const;                   // default COPY|MOVE|LINK
DWORD UIElement::OnDragEnter/OnDragOver(DragEventArgs&);         // returns effect
void  UIElement::OnDragLeave(DragEventArgs&);   DWORD UIElement::OnDrop(DragEventArgs&);
void UIElement::SetDragSource(std::function<void(DragDataBuilder&)>, DWORD allowed = COPY|MOVE|LINK);
ZSignal<DragEventArgs&> DragEnter, DragOver, DragLeave, Drop;

// ---- drag & drop: whole-window (when no drop-enabled element is under the cursor) ----
void Window::SetDropTargetEnabled(bool);   bool Window::IsDropTargetEnabled() const;
ZSignal<DragEventArgs&> Window::DragEnter, DragOver, DragLeave, Drop;   // x/y = client-area DIP

// ---- Expander: collapsible card ----
class Expander : public UIElement {
    Expander(const std::wstring& title = L"", const std::wstring& subtitle = L"");
    void SetTitle/SetSubtitle(const std::wstring&);   void SetContent(std::shared_ptr<UIElement>);
    std::shared_ptr<UIElement> GetContent() const;
    void SetExpanded(bool);   bool IsExpanded() const;   void Toggle();
    void SetIcon(Icon, float size = 22.0f);   // leading icon (None = none)
    ZSignal<bool> ExpandedChanged;
};

// ---- SettingsList: settings row list ----
class SettingsList : public UIElement {
    void AddRow(Icon, const std::wstring& text, const std::wstring& subtitle, std::function<void()> onClick, const std::wstring& id = {});
    ZSignal<int> RowClicked;
};
```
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

###chapter: Theme system | Theme (v1.19.0+)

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

###chapter: Imperative community capabilities | Flyout, input layers, data/professional controls, DrawSurface (v2.1.0)

> v2.1.0 absorbs the imperative C++ capabilities from the community edition's eight-layer merge plan. It does not introduce declarative JSON UI, ViewModel, binding expressions, a designer, responsive layout, or legacy Windows rendering fallbacks.
>
> **Latest community reference and acknowledgement**: the plan, API shapes and interactions in this chapter — Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, form/common/professional controls, DrawSurface/VectorGeometry, SystemTray and PathPicker/FileDropZone — were referenced and manually adapted from the ZufyUI community fork maintained by **whrct22（gitee）**: <https://gitee.com/whrct22/ZufyUI> (MIT). No code was imported wholesale; every part was reviewed and rebuilt as an imperative official-mainline implementation. Thank you, whrct22（gitee）, for the contribution; see `THIRD_PARTY_NOTICES.md` for full source details.

## Flyout / RichToolTip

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

## Input hit shapes and layers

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

## Data, forms, professional controls and drawing

- `ViewDataSource` / `DataGrid` support synchronous rows and asynchronous pages, source-column order, sorting/filtering, edit history, CSV import/export, and Flyout cell editing. They never automatically bind a ViewModel.
- `ZufyUIWidgets.h` adds date/time, colour, shortcut, search, tag, notification, pagination, rating, skeleton, stepper, navigation, and form controls. `ZufyUIWindowTool.h` adds `SystemTray`, `FormField`, `PathPicker`, and `FileDropZone`.
- `InfoBar` and `Notification` start hidden; only `ShowMessage` reveals content and the optional close button. The close button has no normal background and fades only from transparent to a deepened version of the current notice tint. It closes immediately on mouse-down so no separate pressed state is shown. `SetClosable(false)` removes its capability entirely, and `Notification` does not add a second outer close button.
- `Breadcrumb` is a filesystem-agnostic port of the ZExplorer address bar: Surface fill, Border stroke, 3 DIP padding, 6 DIP corners, a default Home glyph, path segments, `›` separators, a 180 DIP per-segment cap with middle elision, an available-width-driven `...` full-path menu and a blank edit region on the right. `SetPathCodec` injects parser/formatter callbacks for path-language text ↔ logical segments; `SetLeadingIcon` / `SetLeadingText` replace the leading glyph or text; `SetEditable(false)` disables blank-click editing. Segment clicks only raise `Navigate`; clicking the blank area calls `BeginEdit` and selects the full path. Enter commits and Esc cancels; `SetPathValidator` injects filesystem or application validation, while `ValidationFailed`, `IsError()` and `ValidatePath()` expose errors.
- `PathPicker` is a Card composition with an optional custom title, an editor and a white square button aligned on the right. Its default path always invokes the existing `FileDialog` Shell file/folder API; files can be dropped, and `Mode` / `SetFilesystemValidation` drive validation/error state plus optional Cancel/Apply. `ValidationError::{None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError}` distinguishes empty input, invalid characters, a missing path, a file/folder type mismatch and an inaccessible path. `SetAllowEmpty(true)` treats an empty value as valid so callers can route it to their own special branch. `ValidatePath` / `DescribeValidationError` validate and describe any candidate before commit; `GetValidationError` / `GetValidationMessage` expose the current state. Text input validation is debounced by 300 ms while external picks and programmatic updates validate immediately. `SetOptions` leaves files, folders, filters and multi-selection policy to the caller; `SetPicker` is only an injection point for caller policy or tests. `ShowDropFlyout` reuses the same PathPicker content controls without adding the Flyout title bar or an extra Card shell; its zero-margin content surface is a full-area drop target and remains pinned/open on focus loss. Its fade-in is disabled so a second open never stalls semi-transparent, and pointer movement directly drives dragging the blank surface. Cancel and Apply both close the flyout and call `ShowActivate(ActivateMode::All)` to restore the main window to the foreground.
- `DatePicker` defaults to a compact date button. Clicking it opens a complete three-level selector: weekday captions plus a 6×7 day grid, a 4×3 month preview, and a 12-year page preview. Clicking the month/year heading moves down one level; the previous/next controls navigate at the active level; choosing a day commits and closes. Day/month/year cells fill Grid tracks instead of retaining the Button default width and clipping the last two columns outside the popup. DatePicker itself owns all three layers and their data; when the year view moves between 12-year pages, it mirrors PageHost's matrix transition using an old-page snapshot and the new page sliding in parallel across the full width. Clicking the year-range heading again opens a year input page: the title stays at the top, the numeric editor spans the full width and is vertically centred in the middle region, and compact Cancel/Apply buttons sit at the bottom right with neutral Cancel and accented Apply; out-of-range input is rejected with the error state. Entering a month/year overview scales the new layer `1.16 → 1` while the old layer shrinks and fades; returning to detail scales the new layer `0.82 → 1` while the old layer enlarges and fades; opening the picker scales `0.92 → 1`. Every transition is clipped to its layer bounds so text never paints over the Flyout shadow. Button backgrounds and inner text share the same real opacity, and the outgoing layer disables hit testing so it cannot block clicks on the incoming layer. The Flyout window's own animation clock drives everything.
- `SetSelectionPrecision` supports year-only, month-only and day selection; display text and commit behaviour follow that precision. `SetDateLimits` / `SetMinDate` / `SetMaxDate` cover year, month and day boundaries: unavailable days, months and years are left blank, navigation buttons disable at the limits, and both programmatic `SetDate` and year input are clamped to the allowed range. `ShowMonthView / ShowYearView` still enter a preview level directly through the imperative API.
- `TimePicker` defaults to a compact time button; clicking it opens a `Flyout` with a large time preview and equal-width hour/minute/second editors shown according to precision. Now / Cancel / Apply split the bottom row equally; Now and Cancel use ordinary translucent neutral fills, while Apply uses the accent fill. `SelectionPrecision::{Hour, Minute, Second}` selects hour-only, minute or second granularity; `SetTimeLimits / SetMinTime / SetMaxTime` cover complete hour/minute/second bounds. Invalid or out-of-range fields enter the error state immediately, the preview reads "无效时间", Apply is disabled and submission is rejected, and fixing the text restores the valid state immediately.
- The swatches, HEX row and channel rows in `ColorPicker`, plus the tag grid in `TagInput`, honour a finite parent width instead of widening the form into horizontal scrolling.
- `TextEdit` consumes the wheel only while it still has local scroll range and returns false at the boundary so an outer `ScrollViewer` can continue. `CodeEditor` colours keywords, strings, numbers and comments separately, uses roughly 10% accent for the current line versus 30% for selection, and refreshes colours on theme changes.
- `ZufyUIProfessional.h` provides `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, `DockingManager`, `RibbonBar`, `DiagramCanvas`, and the WebView2 host adapter. FileExplorer remains deferred as a ZExplorer-style independent extension; PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar have been removed from the official library.
- `MarkdownView` parses inline code, escaped backticks, emphasis, links, headings, quotes, lists and code fences. `DiagramCanvas` centres node text horizontally and vertically by default and exposes `SetNodeTextPadding` / `SetNodeTextAlignment`.
- `DrawSurface` layers are created only through C++ structures and methods. Each layer has five `VisualState` fills; a state change blends directly from the current value to the target, and drawing and hit testing share the same shape.
- `ZufyUIVector.h` provides a normalized path packet, SVG path-data parsing, union/intersect/xor/exclude geometry combinations and length queries. It is a vector-image resource, never a UI tree description.

```cpp
struct ViewDataSource {
    int rows = 0, columns = 1;
    std::function<std::wstring(int,int)> read;
    std::function<void(int,int,const std::wstring&)> write;
    std::function<int(int)> parent;
    std::function<std::wstring(int)> header;
};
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
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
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

###chapter: DSL | Fluent construction (ZufyUIDsl.h, v1.19.4; extended in v1.20.0)

> This chapter starts with copy-ready examples, then gives the API summary. `ZufyUIDsl.h` is an optional layer and changes no control tree; when a name is uncertain, use the header and this chapter — do not guess from Qt habits.

## Minimal runnable example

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

## Variables, handles and `Ref<T>`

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

## Event binding

- The DSL form is a signal member pointer: `.on<&Button::Clicked>(...)`, `.on<&ToggleSwitch::Toggled>(...)`.
- The core signal form also works: `btn->Connect(btn->Clicked, ...)`.
- There is no `Button::OnClicked` and no chained `.On(...)`. `Button::Clicked` is legal only in a member-pointer position such as `.on<&Button::Clicked>`.

## Two ways to use `WindowApp`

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

## Common mistakes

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

## API summary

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

###chapter: Accessibility & Debug Channel | UIA + SetDebugEnabled (v1.17.0)

## Accessibility (UIA)

- The provider comes from `ZufyUIWindowTool.h`; element APIs are in the "Element base" chapter.
- Window APIs: `SetAccessibilityEnabled(bool)` (on by default), `FocusElement`, `GetFocused/Hovered/PressedElement`.

###block_red_start
**Pitfall**

- the library stores no history and does no file I/O; the provider reflects only the current frame. `WM_GETOBJECT` is handled only when enabled.
###block_red_end

## Debug / automation channel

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

###chapter: Version digest | v1.15.0 → v2.1.0

> Only the changes that affect your code are listed.

- **v1.15.0**: data-view virtualization (`SetItemCount` etc.) + hide/filter/visible-order sort (two coordinate systems); cross-thread/locking hardening; `ComboBox` source-index API; `TreeView::BeginUpdate/SetNodeText`.
- **v1.17.0**: **UIA accessibility** (on by default); **external debug/automation channel** (`SetDebugEnabled`, off by default, commands 1~22); **layout stretch weights** (`ColumnBox`/`RowBox`/`GridLayout` distribute leftover by weight); **automatic ellipsis tooltips** (Label/Button); `CaptionButton::Kind::Pin`; `TreeView` node `bgColor` / `Get/SetScrollOffsetY` / `ScrollToNode`; `Window::DefaultBackdropColor` pure white.
- **v1.18.0**:
  - New `ZufyUICharts.h`: `ChartBase` / `BarChart` / `LineChart` / `PieChart`; `BarChart` horizontal orientation; `PieChart` wheel zoom.
  - New `TextEdit` multi-line editor/viewer; `TextRun`; base `AcceptsTab()`.
  - `UIElement::ReleaseDeviceResourcesRecursive()`; `PageHost` delayed hidden-page cache release (~1.2 s); `ScrollViewer::UseCache()=false`; `SetUseCache(false)` frees immediately.
  - Library fixes: `Snap` DPI scale also set on the UI thread; `ZSignal::Fire` RAII exception safety; `TextBox` shift+click; `Slider` zero-width NaN guard; `ListView` pooled-label re-measure on width change (`poolW_`).
- **v1.19.0**:
  - New **drag & drop** (`ZufyUIDragDrop.h`): `Window::BeginDrag` + `DragDataBuilder`; element `SetDropTargetEnabled` / `OnDragEnter/Over/Leave/Drop` + signals; `Label`/`Button`/`TextBox`/`TextEdit`/`ComboBox` accept and start drags; drag files out to Explorer.
  - New `Expander` (collapsible card: smoothstep easing + rotating arrow + header hover highlight), `SettingsList` (settings rows); image display uses `Label::SetImage` + `SetImageFit` (scale to fully visible).
  - `ComboBox` dropdown arrow is now a chevron that rotates with expansion.
  - Text drag now has **move** semantics: the source deletes the original selection first, then inserts at the drop point (private format dedups same-control drags).
- **v1.19.1**:
  - `TextEdit` undo/redo switched to the **standard scheme** (stack top = current state): both undo and redo **restore the selection and cursor** of that point; Backspace/Delete/typing/paste are one step each; drop insert/move are undoable and redoable.
  - `ScrollViewer`: content is measured at the **viewport width** (fixes "clipped cards" and wrong scroll range from an infinite desired width for FillWidth/wrapping content); content is measured **twice** (re-measured at the narrower width once a vertical bar appears); the content element's own **`margin` is honored**; the clip gets a **1px bleed** so edge borders are not cut in half.
  - The drop caret now shows even when the target is **unfocused**; during a drag the **source selection is preserved** and a preview caret shows at the drop point; dropping inside the original selection is a no-op.
  - `Expander`: header hover highlight (no longer covering the card border), arrow rotates with the collapse easing, `SetIcon` leading icon.
  - Whole-window drag & drop: `Window::SetDropTargetEnabled` + window-level `DragEnter/DragOver/DragLeave/Drop`.
  - Image display merged into `Label` (new `SetImageFit`); the standalone `ImageView` is removed.
- **v1.19.2**:
  - New top **menu bar** `MenuBar` (VS-style: click opens the `Menu`; hovering only highlights, **no auto-expand**; the open entry stays **pressed** until the menu closes; overlaid on the custom title bar by default, empty areas pass through so the title bar stays draggable).
  - New bottom **status bar** `StatusBar` (left/right panels: optional icon + text).
  - `Window`: `SetMenuBar` / `SetStatusBar` / `SetMenuBarInTitleBar` / `SetShowTitleText` (title text and an on-title-bar menu are **mutually exclusive**).
  - `Menu` gains an `onClosed` callback; `MenuWindow::OnPopupClosed`.
- **v1.19.3**:
  - New **theme system** (`ThemeRole` / `Theme` / `ThemeManager`; `Light/Dark/HighContrast`; window-level `SetTheme`; `UIZSignals::ThemeChanged/ThemeReapply`) — one palette by role; re-applied to the visible subtree on page/tab switch.
  - **Follow system**: reads the registry light/dark + system accent, handles `WM_SETTINGCHANGE` / `WM_THEMECHANGED` / `WM_DWMCOLORIZATIONCOLORCHANGED` / `WM_SYSCOLORCHANGE`; `ThemeManager::SetFollowSystem(bool)`.
  - **Explicit instance color wins**: once a control's `Set*Color` is called it is flagged "user-colored" and the theme no longer overrides it; ListView items / TableView cells+rich cells / TreeView cells / headers / alternating rows / Tab selected+hover / radio / NumberBox hover / CheckBox hover all themed.
  - `Backdrop` token (window base white/black); window periphery (caption buttons) follows the **system** theme; `ThemeManager::Map` color remap.
  - Fixes: `ThemeReapply` connection leak (UAF); `SyncThemeBackdrop` swallowing user tint; ListView/TableView/TreeView theme overriding per-item colors.
- **v1.19.4**:
  - New **DSL** (`ZufyUIDsl.h`): `Ref<T>` (`with/on/add` + layout shortcuts), `Make<T>`, `Col/Row/Grid` and per-control short factories — fluent construction / subtree assembly / signal wiring; demo gains a "DSL" page.
  - Fix: `CheckBox` hard-coded `width_/height_` in its ctor → treated as a **fixed width** in `RowBox/ColumnBox` and the **label was clipped**.
  - `ListView/TableView` `RefreshChildren` cache criteria collapsed into a **single signature** `ChildrenSig()` (criteria in one place, harder to forget); consistent with `TreeView`.
  - `ChartBase::MeasureOverride`: falls back to `420×260` when `fill` but unconstrained/no size (no longer collapses to 0).
  - `Window::SetMinSize` default content measure gets a **600 DIP** width floor; `pch.h` `ZufyUI_DEBUG` now `#ifdef _DEBUG`; `Theme::HighContrast` role colors distinguished (no longer all-yellow).
- **v1.19.5**:
  - DSL enhancements: `dsl::App()` / `WindowApp` window builder (fluent config + `run()`); `Page()/Menu()/Settings()` short factories; **SFINAE-gated** per-control sugar (`text/checked/value/placeholder/padding/category/series/slice/item/menu`).
  - The demo "DSL" page uses the sugar and chart composition (`Pie().slice(...)`, `Bar().category(...).series(...)`, `Progress().value(...)`).
- **v1.19.6**:
  - Fix: `ListView` button mode checkbox **hit test was 4px off** (now aligned with the draw / child left edge).
  - Fix: `Label::MeasureOverride` wrap branch **ignored inline children width** (wrapping Labels with `AddChild` squeezed/overflowed text).
  - Docs: version is now a **single source** (`API.md`/`README.md` headers reference the `ZufyUI.h` macro; the generator `mdapi2html.py` injects `{{ZUFYUI_VERSION}}`); cleaned stale items (`ImageView` default row, `Sort`→`SortItems`, `Menu::onClosed`, chart fill wording, README menu `+90MB` history entry); `mdapi2html.py` fixes `--theme auto` semantics and `c++`-style language names in the code-fence regex.
- **v1.19.7**:
  - Fixes: `ChartBase` swapped horizontal/vertical scrollbar allowance (`viewW` uses the vertical bar, `viewH` the horizontal) → rightmost/bottom content unreachable; `NumberBox` wheel focus check (focus is on the inner `TextBox`); `lastActiveAnimElements_` dangling (erased from the anim sets on destruction, prevents random crashes); `Menu::ShowAt` throwing `bad_weak_ptr` when not shared-owned; `ChildrenSig` missing `EnsureView`; `TreeView::SetDefaultExpandDepth` not applied by `AddRoot`/`AddChild`.
  - Fixes: `ColumnBox`/`RowBox` spacing counts only layout-participating children; `GridLayout` row/col count skips invisible; `Label` wrap ignored/duplicated spacing; `ListView`/`TableView` clear `childrenView_` before releasing labels and release pooled/rich/cell labels; `Window::defaultIMC_` via `ImmAssociateContext`; `DragData::GetFiles` buffer `len+1`; `TextEdit` fires `SelectionChanged` when clearing a selection; `MessageBox` default title localized.
  - Added `TODO.md` (merges the former `FEATURE_PLAN.md`/`OPTIMIZATION_PLAN.md`; the single authoritative backlog).
- **v1.20.0**:
  - **DSL**: `root()` now accepts **any `Layout` subclass** (previously only `Col` had a dedicated overload, so `Row`/`Grid` failed to compile because `Ref` → `shared_ptr<Layout>` needs **two user-defined conversions**); `titleBar/menuBar/statusBar` likewise take a `Ref<T>` directly.
  - **DSL**: `add()` dispatches on the container's real API (`ColumnBox`/`RowBox`/`Label` → `AddChild`; `PageHost` → `AddPage`, skipping non-`Page` arguments; `GridLayout` goes through the new coordinate API). Added `dsl::Cell(row,col,child[,rowSpan,colSpan])` and `Ref::cell`, the `apply()` escape hatch, and `Wrap()`.
  - **DSL**: more shortcuts — size limits (`minWidth/minHeight/maxWidth/maxHeight/minSize/maxSize`), stretch weights (`weight/hWeight/vWeight`), `cache/bleed/clipRect/noClip/cursor/dropTarget/contextMenuEnabled/accessible`, `spacing` (single-arg on `Col`/`Row`, two-arg on `GridLayout`), `padding(Thickness)`, `background/textColor`, `align` (GridLayout); per-control sugar gained `image/imageFit/items/rows/cols/header/cell/root(s)/separator/submenu`; new factories `RadioGroup()/ScrollBar()/Glyph()` (`Image` is a resource object, not a `UIElement`, so it has no factory — use the `Label::SetImage` sugar).
  - **DSL**: `WindowApp::run()` **now calls `Show()`** — `Window::Create` does not show the window, so the previous implementation ran a **message loop with no window** (looked like a hang); added `hidden/minSize/position/frameRateLimit/theme/useAppTheme/dropTarget/icon/titleBarVisible/showTitleText/menuBarInTitleBar` and the window signal hook `on<&Window::Closed>` (`Window`'s signals are plain members, there is no `Connect`); `WindowApp` is now **movable** (it holds a `unique_ptr<Window>`, because `Window` itself is neither copyable nor movable).
  - **Fix**: null guards in `ColumnBox`/`RowBox`/`GridLayout::AddChild` — the DSL's variadic forwarding can pass `nullptr`, which used to dereference a null pointer.
  - **Fix**: `ZufyUIWindowTool.h` was **not self-contained** — it used `Label`/`Button`/`ColumnBox::AddChild` without including `ZufyUIWidgets.h`, relying on the caller to include it first (`pch.h` happened to do so); the include is now present and the header can be included on its own.
  - **Tooling**: new `tools/build.ps1` (one shot: **auto-fix BOM before building** → kill processes holding files → build demo + `ZufyUIDebugger` → run self-tests), `tools/ensure_bom.ps1` (adds a UTF-8 BOM only to C++ sources that contain non-ASCII and lack one, preventing the GBK misparse behind `C2143/C2259/C2888/C4819`), and `tests/zufyui_tests.cpp` + `tools/run_tests.ps1` (47 compile-time/runtime assertions, no window created, runnable from a shell or CI).
- **v1.21.0**:
  - **Fix**: `Card` flashed a **blue hover border** — the theme applier set `SetHoverBorderColor(Accent)` on cards, a behaviour cards never had; removed (hover still changes the background).
  - **Fix**: `ProgressBar` **inner fill radius no longer matched the outer frame after stretching** — the track, the clip geometry and the border still used the member `height_` (construction-time height) while only the fill used the arranged height; all three now use `arrangedRect_.height / 2`.
  - **Fix**: `Button` captions were **ellipsized even with room to spare** — `MeasureOverride` returned a constant `width_` (set to `DefaultWidth = 120` in the constructor); it now grows to fit the text (`max(width_, textWidth + 2*padding)`), with `Button::AutoSizeToText` (static, default `true`) and `SetAutoSizeToText(false)`. **This is a layout behaviour change.**
  - **New**: `ToggleSwitch` uses **duration-driven ease-in-out** (`DefaultAnimationDuration = 0.25s`, stops exactly on time); also fixes mouse-click/keyboard paths that bypassed `SetOn` and therefore never started the animation (the "instant snap").
  - **New**: `ProgressBar` value **easing** (`DefaultValueAnimDuration = 0.22s`; fill and percentage text move together).
  - **New**: `SplitView` **collapse**: dragging within the edge threshold first shows an "about to collapse" overlay (translucent accent + direction arrow, alpha fade, **content untouched**); the pane collapses on release (size eases to 0); afterwards a small button is drawn **on top of the content** at that edge (rounded light grey + arrow pointing in the expand direction + hover easing), and clicking it eases that side from 0 to its minimum limit. `SetCollapseEnabled(false)` disables the whole feature. Public API: `SetCollapseEnabled/IsCollapseEnabled/SetCollapseThreshold/CollapseFirst/CollapseSecond/Expand/IsFirstCollapsed/IsSecondCollapsed/GetCollapsedSide/IsCollapsing/GetCollapseProgress/SetExpandButtonColors/SetExpandButtonSize` plus the `CollapsedChanged(int)` signal.
  - **New**: `detail::EaseOutCubic` / `detail::EaseInOutCubic` (duration-driven easing, one shared convention for in-library animations).
  - **New**: `ThemeRole::Shadow` (**appended at the end of the enum** so existing values keep their numbers) with Light/Dark/HighContrast values; `UIElement::DefaultShadowColor`/`SetDefaultShadowColor`; `Window::SetBackdrop(Backdrop)` follows the theme (the `tint` overload means "locked") plus the `ApplyThemeToBackdropParams` hook.
  - **Fix**: `PieChart` **Ctrl+wheel zoom did nothing** — `PieChart`'s own `zoom_` shadows `ChartBase::zoom_`, so delegating to the base only changed the base's copy; the pie now handles Ctrl itself via `SetZoom`. Semantics are explicit: **Ctrl+wheel = zoom / plain wheel = pan only**.
  - **Fix**: chart wheel panning "did not move" — the wheel path was missing `SyncScrollPositions()` (it changed `scrollX_/scrollY_` but never recomputed `baseX_/baseY_`).
  - **Fix**: documented that `ColumnBox` arranges a child **without an explicit width** at the available width (horizontal stretch ignores the weight) — so "make a card hug its content" means wrapping it in a `Row`; and that a `SettingsList` placed in a `Card`'s built-in `GridLayout` (auto columns pass `FLT_MAX`) degenerates to zero width — use `SetLayout(Col(...))` + `SetFillWidth(true)`.
  - **Tooling**: `tests/zufyui_tests.cpp` 62 → **85** assertions (regressions for this batch: button auto-size on/off, label width follows text, progress/toggle easing convergence, SplitView collapse and expand-to-minimum).
- **v1.22.0** (**contains breaking API changes**):
  - **Fix**: `MessageBox` (and any modal) **first click falling through to the window behind** — when a modal is opened from inside `Window::OnMouseUp`'s slot, that function's trailing `ReleaseCapture()` only runs after the modal loop ends, so the main window keeps `SetCapture` for the whole modal and Windows routes mouse input to the capture window; `Window::RunModal` now does `if (GetCapture()) ReleaseCapture();` before entering the loop.
  - **Fix**: `ScrollViewer` **scroll chaining** — it no longer swallows the wheel at the top/bottom (returns `false` to bubble up the parent chain when that axis can't scroll further), so the outer page keeps scrolling.
  - **Fix**: `SplitView` **expand had no easing + expand button jumped sides** — the old `Expand()` cleared the collapsed flags before starting the animation, but `PaneLengths` keyed off them; now a single `collapseSide_` drives both directions and is cleared only when the animation finishes.
  - **Breaking · P0-1**: member functions with **default arguments split into non-defaulted overloads** (so `.with()` works): `TreeView::SetCheckable(bool)` + `SetCheckableShallow(bool)`; `SetNodeCheckable(node,bool)` + `SetNodeCheckableRecursive`; `SetNodeEnabled(node,bool)` + `SetNodeEnabledRecursive`; `SetNodeCheckState(node,state)` + `SetNodeCheckStateFull(...,updateChildren,updateParent)`; `ListView::AddItem(text)` and rich-item **`AddItemWidget(shared_ptr<Label>)`** (old name dropped); `RadioGroup::AddItem` / **`AddItemSelected`** / `AddButton` / **`AddButtonSelected`**; `Menu::AddCheckItem(text,checked)` / **`AddCheckItemCb`** / **`AddCheckItemRadio`**.
  - **New · P0-2**: collision-free aliases `make_slider/make_card/make_page/make_menu/make_menu_bar/make_status_bar/make_radio_group/make_scroll_bar/make_expander`.
  - **New · P1-2**: `Page::SetScrollableContent(content)` — one line wraps the whole page in a `ScrollViewer` + margin.
  - **New · P1-4**: `ThemeManager::RegisterHook` / `RegisterSubtreeApplier` return a **RAII `HookHandle`** (auto-disconnect on destruction); the library's own fixed hooks use `RegisterHookPermanent` / `RegisterSubtreeApplierPermanent`.
  - **Docs · P3**: added `docs/pitfalls.md`; `AGENTS.md` gained a "chaining / API conventions" section.
- **v1.22.1**:
  - **Fix (layout)**: `RowBox` / `ColumnBox` `ArrangeOverride` did not clamp each child's `base` to its min/max before distributing leftover → a child with `SetMinWidth/Height` pushed its extra space onto a stretching sibling, **overflowing the row/column** (classic case: a `SetMinWidth` label + `SetFillWidth` slider → the slider grew too long and spilled outside its card). Now `base = clamp(base, min, max)` before computing leftover.
  - **Behaviour**: `ColumnBox` / `RowBox` / `GridLayout` **no longer shrink content** — insufficient space now **overflows** and is left to an outer `ScrollViewer` (desktop UI does not compress content). `GridLayout` dropped its proportional row/column compression on overflow.
  - **Fix (alignment)**: `GridLayout`'s `SetHorizontalAlignment/SetVerticalAlignment` never took effect because the test `colStretchWeights.empty()` was always false; now it checks "all zero", so `Center/End` work (only when no column/row stretch weight is set).
  - **Fix (text/IME)**: `TextBox` / `TextEdit` now merge **UTF-16 surrogate pairs** (emoji / beyond-BMP) and insert them as one unit; `←/→`, `Backspace`, `Delete` move/delete across the whole pair. **On losing focus** the control clears its own composition state and the `Window` cancels the IME composition (`ResetImeState()`) — both control and program IME state reset. `TextBox::SetImeEnabled(false)` also clears composition.
  - **Fix (accessibility)**: `GetAutomationIdOrAuto()` now uses a **per-window** counter (`Window::NextAccessibleAutoId()`), so multi-window/multi-root ids no longer collide; `ElementProviderFromPoint` descends **child-before-parent** to the deepest hit (e.g. a Button embedded in a Label).
  - **Fix**: data view item/cell placement `bleedY` is read from each element's `GetBleed()` (no longer a fixed `3.0f`), so shadows/bleed aren't clipped; `indicatorY_` is initialised to `-1` so the selection indicator snaps on the first frame.
  - **Fix (visual)**: the focus ring uses `ThemeRole::FocusRing` and `Theme::cornerRadius` (was a hard-coded blue + fixed 4); in `WM_NCHITTEST` the custom title-bar buttons take priority over the resize border (the maximize-button corner is no longer taken by `HTTOPRIGHT` → Win11 Snap Layouts can appear).
  - **Engineering**: `pch.h` no longer includes the library headers (editing a lib header no longer rebuilds the whole PCH); added `UIElement::MarkUserColor()` centralising 40+ "user colour" markers; removed dead code `ListView::FindEnabledFrom`.
- **v1.23.0**:
  - **New · `ZufyUIHwndView.h` (`HwndView`)**: native HWND content host. Because the main window is NRB+DComp (child HWNDs are not composited), it uses a **top-level owned popup** as the host; `SetContentHwnd` re-parents the external window as its `WS_CHILD` (cross-process allowed) and shows it. Moving the host moves the child natively; clipping = host client + `SetWindowRgn` (element rect ∩ window client ∩ ancestor `GetClipRect`, incl. the `ScrollViewer` viewport). Supports `SetObscured`, `SetOnBoundsChanged`, `SetFill*`.
  - **New · `Window` external-visual attachment**: `CreateExternalVisual()` (WinRT `ContainerVisual` inserted atop the root visual, for WebView2 `put_RootVisualTarget`), `SetExternalVisualBounds` (DIP→physical px), `RemoveExternalVisual`; `AddOverlaySync/RemoveOverlaySync/SyncOverlays` (unified overlay sync).
  - **Performance**: overlay sync is now a **single window-level point** (`WM_MOVE/WM_SIZE/WM_DPICHANGED` immediate + one shared 16ms fallback timer) instead of a per-instance timer; DPI/client cached; redundant `SetWindowPos` skipped and `SWP_NOSIZE/NOMOVE` used as appropriate; the demo's color pattern is cached into a DIB.
  - **Fix · `NumberBox`**: the empty-text error clears once the text becomes a **valid number**; `ResetToDefault` force-clears the error after notifying the app; step/clear buttons fire **on press** (no re-check against the moving rect; fixes staying red after the × button).
  - **Fix · data-view fill**: `ListView`/`TableView`/`TreeView` `MeasureOverride` honours `SetFillWidth/SetFillHeight` (like charts) instead of always returning the default 200/400.
  - **Demo**: new "Native HWND" page (GDI color pattern + Card/Grid/Column/ScrollViewer layouts + an out-of-process `--outproc` producer window hosted by `HwndView`).
- **v1.23.1**:
  - **Fix (layout / hit-testing)**: `PageHost::MeasureOverride` now **measures every page**. Previously `PageHost` only arranged pages while `Page::Arrange` re-measured solely on a size change, so page content made visible at runtime (e.g. an `Expander` card revealed after a combo-box selection) was never re-measured: the new element kept a zero `arrangedRect` (no border, `HitTest` failed) until the window was resized. Clean pages hit the `Measure` cache, so no duplicate work is added.
- **v1.23.2**:
  - **Build**: added `/bigobj` to the **Debug|Win32** / **Debug|x64** configurations of `ZufyUI.vcxproj` / `ZufyUIDebugger.vcxproj` (Release already had it); the full Release/Debug matrix passes.
- **v1.23.3**:
  - **Button**: the internal `Label` is a real child now (rich content via `GetLabel()->AddChild` / `SetContent`); added the drop 2x2 switches (`SetDropWriteBack` / `SetDropOpenOnClick`) and a single-select menu (`DropSelected` / `DropMenuOpened`).
  - **Fix ? drop-menu position**: `GetDpiScale()` returns 96/144 (not 1.0/1.5); the old multiplier sent the menu to the screen bottom-right. Dividing by 96 places it under the button, and the demo no longer shows a MessageBox.
  - **Fixes**: `SetBackdrop(Acrylic/Mica)` no longer covers the system material with opaque white when no tint is set; `ListView::SetItemHeight` is clamped to >=1px and Draw/hit-testing no longer divide by zero.
  - **Docs/cleanup**: documented `HwndView` cross-process risks; removed the redundant `WM_ACTIVATE` check, added `<cstring>`, removed the demo's empty callback.
- **v1.24.0** (**contains breaking changes**):
  - **Signal lifetime**: `ConnectionState::alive` is atomic; `Connection::disconnect` / receiver destruction logically cancels pending `UIThread` / `NewThread` tasks; `Fire` concurrent with signal destruction is explicitly UB.
  - **Receiver context**: `UIElement` / `Window` derive from `ConnectionOwner`; `elem->Connect(...)` / `Connect(elem, ...)` / `sig.connect(elem, ...)` disconnect with the receiver; added free `Connect` and `ConnectWeak`.
  - **Breaking**: `ZSignal` is neither copyable nor movable; member-function pointers use `Connect(elem, sig, &Class::Method)` / `ConnectWeak`; `elem->Connect(sig, &Class::Method)` is no longer supported.
  - **Notes**: `Menu` / `MenuItem` / `Timer` still use `signal.connect` and do not auto-disconnect; signal arguments are passed as lvalues.
- **v1.25.0**:
  - **New · `Drawer`**: left/right/top/bottom × Overlay / Push / Permanent; rounded scrim, rounded panel/border/outer shadow, Esc and outside-click dismiss.
  - **New · `Window::AddKeyHandler / RemoveKeyHandler`**: temporary window-level key handlers.
  - **Improvement**: `ScrollViewer` clip bleed follows the content `GetBleed()`; tests renamed to `zufyui_tests`, signal-focused and Drawer tests added (213 assertions).
- **v2.1.0**: absorbed the community edition's eight-layer imperative plan: three-stage `PaintOverride` plus bitmap/custom brushes, complete Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, date/colour/search/tag/notification controls, LogViewer/CodeEditor/HexView/JsonViewer and other professional controls, DrawSurface and VectorGeometry; added SystemTray/FormField/PathPicker/FileDropZone. Private composite controls PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are excluded from the official API, and FileExplorer is deferred to a separate extension.
- **v2.0.1**: added per-window/app-wide `DisplayAffinity` capture protection, the app default, applied-state reporting and change signal; added borderless monitor fullscreen that restores style, placement and title-bar state, refits after DPI/display changes, and is demonstrated with F11 / Esc.
- **v2.0.0**: adds the resource/template/state three-layer `StyleProvider` with app, window, element and part cascades; the built-in Fluent baseline plus Gallery, vendor-gradient and compact examples; 40% translucent large surfaces with global/per-element overrides; whole-card interaction, no default card cache and `Filled/Outer/OuterInner` shadows; unified Row/ComboBox/ScrollViewer width constraints, scrollbar-axis routing, post-wheel Hover refresh and frame-wise exponential scrolling.
- **v1.31.0**: `TableView` gains precise cell hit-testing, no-scroll selection restore and scroll-offset access; `Label::SetText` invalidates its cache explicitly; `ComboBox` drawing, hit-testing, animation and width clamping share the final popup geometry; Home/End and in-row arrow navigation skip unusable menu items.
- **v1.30.0**: context menus support horizontal `MenuItem::Type::Row` rows (2–6 columns, Inline/IconTop, Equal/ContentFit, in-row dividers, independent states, glyph/image icons, shortcuts and submenus); menu-bar placement again honors the content root's margins.
- **v1.29.1**: fixed PageHost EaseOut reverse progress, animated hit-test transforms and page-removal indices; `OnPointerCancel` is wired to `WM_CANCELMODE/WM_CAPTURECHANGED` with an OLE drag-out exemption; `Opening`/`Opened` work again for menus and non-DWM windows.
- **v1.29.0**: pointer/focus/input feedback (cursor states, pointer cancel, TextBox focus styling/caret/password eye, ComboBox keyboard, Slider release, data-view/scrollbar/Expander cursors); window transitions (`SetTransitionDurations` / `PresentationState` / `DefaultWindowSetup`); menu `QueueToUIThread` and PageHost reverse navigation; Expander/SettingsList/chart font inheritance, MenuBar/Button/EnsureVisible fixes; API doc mojibake and chapter 8 title fixes.
- **v1.28.0**: nonblocking Present / high-refresh pacing (`SetNonBlockingPresent` / `SetDisplayFramePacing` / `GetDisplayRefreshHz`); private `IDWriteFontCollection`; UIA root/child provider teardown and `WM_DESTROY` event-map cleanup; menus opt into the same presentation policy by default.
- **v1.27.3**: popup window behavior. `Placement` (center owner/screen), `FollowOwner`, `MoveBounds` (owner client / monitor work area), `CloseReason`, `RequestClose/ForceClose` and close-veto signals; `SetMovable/SetCloseEnabled/SetCloseOnEscape`; custom title-bar buttons follow window policy; reliable popup first frame.
- **v1.27.2**:
  - Window raw-pointer/UIA lifetime: `Window::ForgetElement` centralizes focus/pressed/capture/hover/tooltip/pending-repaint/UIA provider cleanup; `SetParent` detaches before release and `UiaDisconnectProvider` prevents the CFG crash.
  - `TreeView::SetStretchLastColumn` (default on) fills the last column; SplitView button direction/disabled state, full-pane slide transition and collapse clamping; TrayIcon v3/v4 click fallbacks; Drawer close refresh; Card margins; password eye button; MessageBox sizing fix.
- **v1.27.1**: disabled the experimental independent render thread while preserving VBLANK frame sync; adapted context menus to non-DWM chrome; fixed stale menu-bar hover and menu placement after hiding the title bar or switching to the native frame; resize now submits a new frame immediately instead of leaving a transparent/stale picture.
- **v1.27.0**:
  - **Windows 10 Acrylic**: enable `ACCENT_ENABLE_HOSTBACKDROP` before creating the HostBackdropBrush on Win10, preserving the custom blur/tint/noise chain; stop writing Win11-only DWM attributes on Win10.
  - **DWM / Snap**: keep `DwmExtendFrameIntoClientArea({1,1,1,1})` for custom frames on both Win10 and Win11; reapply frame state after `WM_SIZE` / `WM_WINDOWPOSCHANGED`, fixing lost borders/shadows after Snap.
  - **Render driver**: added `RenderDriver` / `SetRenderDriver()` / `GetActiveRenderDriver()` / `GetRenderDeviceName()`; the demo supports `--warp` / `--gpu` and a restart-based home-page switcher. WARP changes only application content rendering; DWM/Compositor may still use the GPU.
  - **Breaking**: removed the public corner API `WindowCorner`, `SetWindowCorner()`, `GetWindowCorner()` and DSL `corner()`; Win10 stays square, Win11 follows DWM, and custom corners require calling Win32 DWM APIs directly.
  - **Controls/demo**: title-bar glyphs fall back correctly to `Segoe MDL2 Assets` on Win10; the maximize button refreshes after Snap/restore; UI animation updates pause during drag/resize.
- **v1.26.0**:
  - **Layout**: explicit Grid size constrains cell measurement; finite Row/Column main-axis allocation for Fill; Card/Page/ScrollViewer honour explicit sizes when empty; Button measures content with autoSize disabled; Label explicit width wraps; ScrollViewer no longer re-measures in Arrange.
  - **UIA**: provider cache/context lifetime synchronized with COM callback threads, fixing CFG `FAST_FAIL_GUARD_ICALL_CHECK_FAILURE`.
  - **Controls**: Expander first-expand/collapse-re-expand/clipping fixes; ToggleSwitch press-drag; Slider immediate drag, click/snap easing, `GetDisplayValue()`.

###chapter: Pitfall index | Quick lookup by topic

###block_red_start
**Pitfall index**

- **Color**: components are [0,1]; use `Color::FromArgb` for integers.
- **Size/layout**: `SetWidth/Height` = fixed size; `SetFill*` = fill parent axis; stretch weights distribute **leftover** space (v1.17.0); charts default to weight 0, `SetFill*` takes effect when the parent gives a constraint and falls back to `420×260` otherwise (v1.19.4).
- **Window min size**: set `SetMinSize` explicitly for windows with long text/charts, or the content measure blows it up.
- **Repaint**: `RequestRepaint()` marks only, **does not schedule a frame**; don't force a frame there (continuous re-render stutter). `InvalidateLayout()` bubbles; `InvalidateLayoutSelf()` does not (pool/virtual rebind).
- **Cache**: on by default; `SetUseCache(false)` for per-frame/heavy controls; release subtrees with `ReleaseDeviceResourcesRecursive()`.
- **Text**: `SetTextFast` doesn't repaint (pool only); `FontManager` layouts/formats are shared read-only; `GetFormat`'s shared format is `ParagraphAlignment=CENTER`, so multi-line custom drawing needs `NEAR` or `GetStyledLayout`.
- **Signals**: `Fire` iterates a snapshot (safe disconnect); `Connection` destructor doesn't disconnect; `DrawOverlay` must filter by window; avoid self-capturing `shared_ptr` lambdas; `AddKeyHandler` handlers run from a snapshot, so removal does not cancel the current pass.
- **Data views**: source-index vs. visible-order coordinates; `Sort` rearranges + clears multi-select, `SortView` only reorders; `parent` is `weak_ptr`; row background via `node->bgColor`; `SetFilter`/`SetViewComparator` store lambdas; row height must be > 0.
- **Multi-line editor**: Tab indents; rich text is read-only; wrap-width change rebuilds all line layouts.
- **Scrollbar**: hosts reserve a gutter via `ShrunkWidthRatio`; idle shrink is **lazy**.
- **Drawer**: `SetContent` is the main content and `SetPanel` is the drawer panel; `SetPanelSize` is the outer size and the default 16 px padding eats into content; Permanent ignores `Close`; the scrim only works in Overlay+Modal, and `SetScrimOpacity(0)` still blocks clicks.
- **Window extras**: `Window` has no size/DPI-change signal; `StatusBar::AddPanel` has no click callback; taskbar COM failures are silent, and `FLASHW_CAPTION` does nothing for a custom title bar.
- **Accessibility/debug**: role drives exposed UIA Patterns; send debug commands with a timeout.
- **DSL (`ZufyUIDsl.h`, optional)**: `root()` takes any `Layout` subclass; `add()` dispatches on the container's real API (`GridLayout` requires `.cell(row,col,child)` or `dsl::Cell(...)`); null children (`nullptr` / empty `Ref`) are always ignored; `with()` takes member function pointers only — use `apply(lambda)` for multi-step logic; `WindowApp::run()` calls `Show()` (`Window::Create` does not show the window), so use `.hidden()` to start hidden.
###block_red_end

###chapter: Appendix | Defaults & signal index

## Common defaults

| Item | Value |
|---|---|
| Root layout | `ColumnBox`, margin 20, spacing 10 |
| `Color` default | `(0,0,0,1)` |
| `Button` size | 120×36 |
| `ToggleSwitch` | 50×24 |
| `ScrollBar` width / `ShrunkWidthRatio` | 8 / 0.30 |
| `TabView` tab height / indicator | 34 / 2.5 |
| `Card` padding / radius | 12 / 8 |
| `ChartBase` size / palette | 420×260 / 8 colors |
| `PieChart` size | 320×260 |
| `TextEdit` font / size / tab | Consolas 14 / 320×160 / 4 |
| `Expander` header height / radius | 66 / 8 |
| `Window::DefaultBackdropColor` | `0xFFFFFFFF` (white) |

## Signal index

- Element: `MouseEnter/MouseLeave/MouseMove/MouseDown/MouseUp/Focused/Blurred/KeyDown/KeyUp/Char`
- Button: `Clicked/Toggled`; TextBox: `TextChanged/ReturnPressed`; TextEdit: `TextChanged/CursorPositionChanged/SelectionChanged`
- ComboBox: `SelectionChanged/DropDownOpened/DropDownClosed`; CheckBox: `Toggled/StateChanged`
- RadioButton: `CheckedChanged/Clicked`; RadioGroup: `SelectionChanged`; ToggleSwitch: `Toggled`
- Slider: `ValueChanged/SliderReleased`; NumberBox: `ValueChanged/TextChanged`; ProgressBar: `ValueChanged`
- ScrollViewer: `ScrollChanged`; SplitView: `SplitChanged`; TabView: `SelectionChanged/TabCloseRequested`
- ListView/TableView/TreeView: `SelectionChanged/ItemClicked(CellClicked)/ItemDoubleClicked/ItemRightClicked/…CheckStateChanged`
- Chart: `PointClicked/CategoryClicked`; PieChart: `SliceClicked`
- Drag & drop: element `DragEnter/DragOver/DragLeave/Drop`; window-level `Window::DragEnter/DragOver/DragLeave/Drop`; Expander: `ExpandedChanged`; SettingsList: `RowClicked`
- Window: `Activated/Deactivated/Closing/Closed/DeviceLost/RenderingError`
- Global: `UIZSignals::DrawOverlay/GlobalMouseDown/WindowActivated/WindowDeactivated/DeviceReset/ReloadAcrylic/Error`
