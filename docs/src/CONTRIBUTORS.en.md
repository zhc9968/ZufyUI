# Third-party contributions

> This section sincerely records the planning, API ideas, interaction models and engineering experience contributed by the ZufyUI community fork maintained by **whrct22（gitee）**.
> Community repository: <https://gitee.com/whrct22/ZufyUI>. It states what was referenced, how it was rebuilt, what the official edition improved, and what was intentionally not adopted.

###chapter: Contribution overview and audit baseline

> **Referenced project**: the ZufyUI community fork maintained by **whrct22（gitee）**, licensed under MIT.
> **Upstream relationship**: the community fork evolved from the official mainline; both share official v1.29.1 (`d41ed868`) as a common ancestor.
> **Difference-report baseline**: at the 2026-12-18 audit, the official repository was v2.0.1 (`127e8a90`) and the community repository self-reported 2.115.8 (`a014ac39`), roughly 628 commits beyond the common ancestor.

The deepest contribution is not one individual control. The author continuously decomposed real desktop UI scenarios into discussable API shapes and boundary cases: popups, input routing, paged data, form validation, complex controls, drawing surfaces, vector resources and Windows 7 fallback. The official edition selected the parts compatible with its imperative C++, single StyleProvider, stable compatibility entry points and clear module layering, then reviewed and rebuilt them.

###chapter: Early contribution: window popup behaviour (v1.27.3)

**Idea from the original author**: a window is more than `Create/Show`. Popups also need placement, move bounds, owner follow, close reasons, vetoable close, caption-button state sync and a stable first frame.

**What the official edition adopted**: `Placement`, `MoveBounds`, `CloseReason`, `CloseRequested` / `CloseAccepted`, owner move bounds, responsive maximize/close buttons, and first-frame `RenderNowSync`. These behaviours were manually adapted from early commit `33c9d7e`, not copied by replacing the community window class.

**What the official edition later improved**: real crash analysis led to a message-stack keep-alive (`enable_shared_from_this` plus a `WndProc`-local `shared_ptr`), unregistering windows before `Closed` callbacks, and releasing the owner's Win32 mouse capture before `RunModal`. The community idea therefore became safer for Shell dialogs and synchronous destruction.

###chapter: The eight-layer adoption plan

**Idea from the original author**: do not think only in terms of “add another control”. Decompose modern UI into reusable layers: visual resources, input hit testing, popups, data, forms, professional controls, drawing surfaces and vector resources.

**How the official edition used it**: the community eight-layer plan became an official imperative checklist: three-stage `PaintOverride` and brushes/bitmaps, Flyout/RichToolTip, HitShape/InputLayers, DataGrid/ViewDataSource, common/form controls, professional controls, DrawSurface, VectorGeometry and SystemTray.

**Key boundary**: the planning method was adopted, not the whole community architecture. Every item had to satisfy the official imperative API, reuse the existing `StyleProvider`, preserve default Fluent visuals and avoid implicit bindings or declarative semantics.

###chapter: Modular engineering direction (v2.2.0)

**Idea provided by the community**: a large UI library should decompose implementations into responsibility modules, expose clear compile boundaries and evaluate optional modern-standard build routes so one edit does not force every consumer to recompile a monolith.

**How the official edition used it**: starting from the official aggregate headers as the only source baseline, v2.2.0 splits them into 43 responsibility headers plus `WindowAccessibility.inl`, arranges six one-way layers, and adds CMake `ZufyUI::*` targets, a five-TU link acceptance test and four optional C++20 named modules. Legacy aggregates remain usable and header-only stays the default.

**What was not copied**: declarative UI, StyleManager, ViewModel and other private composite controls from the community modules do not enter the main library. The official edition also copied no community implementation blocks; it re-established Core ownership of UIA/debug code, minimal includes, module caching and Windows SDK header-unit bridges. Thank you to the community for the modular engineering direction.

###chapter: Flyout / RichToolTip: ideas and lifecycle improvements

**Idea provided by the community**: a popup should own triggers, edge flipping, nesting, outside click, layered Esc close, focus restoration, Pin and dragging instead of making every control invent another top-level HWND.

**Official implementation**: manual `Flyout`, `Hover/Click/RightClick/Manual`, four-way placement, edge flipping, nesting, Pin, dragging, focus restoration and a passive click-through `RichToolTip`. Its surface paints from theme `Backdrop`, with no JSON or declarative node description.

**Official improvements**: the interactive PathPicker Flyout disables fade-in so a second open cannot remain at 65% opacity; the clock connects before first show; blank-area drag is driven directly by `WM_MOUSEMOVE`. For the crash where a button opened a modal Shell dialog, the old Flyout was released inside the nested message loop and the returning `OnMouseUp` dereferenced a dead `this`, the official edition added message-stack keep-alive and early registry removal.

###chapter: HitShape / InputLayers: a more accurate input model

**Idea provided by the community**: hit testing is not just rectangles. Transparent pixels, rounded shapes, ellipses, polygons and stacked layers all participate; modal, observer and pass-through layers should not be guessed by callers.

**Official implementation**: `HitShape` supports rounded rectangles, ellipses, polygons, Direct2D geometry and alpha masks. `InputLayers` manages `Modal/NonModal/PassThrough/Observe/Custom` routing on the UI thread and feeds `DrawSurface` Hover/Down/Up/Cancel handling.

**Official improvements**: paint, clipping and hit testing share one local-DIP geometry; a modal layer remains blocked outside regions; invisible, disabled and outgoing transition layers do not participate. This turns the idea into one unified drawing/clipping/routing/lifetime contract instead of one extra shape class.

###chapter: DataGrid / ViewDataSource: data-layer adoption

**Idea provided by the community**: tables need synchronous/asynchronous fetch, pages, sorting/filtering, writable cells, edit history and export, and those policies should not be welded into one concrete control.

**Official implementation**: pure C++ `ViewDataSource` / `DataGrid`, with synchronous rows, async pages, source column order, sorting/filtering, edit history, CSV import/export and Flyout cell editing. ListView/TableView/TreeView connect through explicit providers or binding methods.

**Improvement and boundary**: the official edition adopted only the imperative data-source interface, not ViewModel, property binding or declarative row definitions. Async batches use revision/lifetime checks so stale work cannot overwrite newer data; mutations still follow the existing `RenderGuard` serialization rules.

###chapter: Theme ideas: from StyleManager to official StyleProvider

**Idea provided by the community**: a theme is not a colour table. It needs resources, rules, templates, visual states, scopes and state mapping so applications can define their own visual language.

**What the official edition did not copy**: v2 already has a unique three-layer `StyleProvider` with resource/template/state resolution at app, window, element and part scope. Community `StyleManager` is a second parallel rule/scope model, so adopting it would create two theme systems. It was intentionally not merged.

**What the official edition absorbed**: the principle that every visual layer must be replaceable. The existing provider gained radial gradients, bitmaps, custom brushes, template measure/arrange/paint callbacks, three-stage Background/Content/Overlay `PaintOverride`, value-origin tracking and stricter cache keys. Controls still own drawing, animation, hit testing, scrolling and clipping; providers change visual values only.

###chapter: Common and form controls: adopt scenarios, rebuild quality

**Idea provided by the community**: modern applications need InfoBar/Notification, date/time, colour, shortcut recorder, search, tags, pagination, rating, skeleton, stepper, NavigationView, FormField and related pieces instead of rebuilding them in every app.

**Official scope**: information notices, date/time/calendar/range, colour palette, shortcut, search/autocomplete, tags/badges, notifications, pagination, rating, skeleton, stepper, navigation, empty state, Toast/TeachingTip, FormField and SystemTray, while keeping official naming, signals and StyleProvider.

**Official improvements**: Notification close glyphs have no normal fill, deepen on hover and close on mouse-down; NavigationView uses a single-column rounded-button TreeView; form grids honour finite parent width so Date/Color/Tag/Search do not widen pages sideways. The community supplied scenarios and control inventory; the official edition rebuilt the visual details and default Fluent feel.

###chapter: PathPicker / FileDropZone: real Shell and specific validation

**Idea provided by the community**: path/file input is more than one TextBox. It needs file/folder/save modes, filters, multi-select, drops, error states and business validation.

**Official implementation**: `PathPicker` invokes the real `FileDialog` Shell API from its right-hand button, accepts drops and offers Cancel/Apply plus a persistent drop Flyout. `FileDropZone` returns extension, count limit and file/folder policy to the caller.

**Official improvements**: generic “invalid path” became structured `ValidationError` values for Empty, InvalidCharacters, NotFound, TypeMismatch and IoError, each with specific text. `SetAllowEmpty` supports workflows where blank is meaningful. The Shell owner is the main window; the topmost Flyout hides first, restores afterwards, and Cancel/Apply close it while bringing the main window back with `ShowActivate(All)`.

###chapter: Breadcrumb: a generic path language from the address-bar idea

**Idea provided by the original author**: an address bar needs segments, separators, long-path elision, an overflow menu and blank-area editing without forcing users to find a separate edit button.

**How the official edition transformed it**: while following the community Breadcrumb direction, the official edition also matched the ZExplorer address-bar shape and removed the filesystem dependency: `SetPathCodec` injects text ↔ logical-segment parsing/formatting and `SetPathValidator` injects arbitrary validation.

**Official improvements**: clicking a segment navigates; only the trailing blank area enters editing; the first edit exposes the full path instead of one letter; leading icon/text are replaceable; errors are queryable; non-filesystem paths such as `::` work. It borrows the generic-address-bar intent and produces an independent official API and interaction.

###chapter: DatePicker / TimePicker: from basic controls to complete interaction

**Idea provided by the community**: dates and times need dedicated year/month/day and hour/minute/second editing, ranges, precision and accessible display rather than concatenating TextBox strings.

**Official implementation**: DatePicker provides 6×7 days, 4×3 month previews, 12-year pages and numeric year input. TimePicker provides a large preview, equal-width time fields and a Now/Cancel/Apply row.

**Official improvements**: Year/Month/Day precision plus full date bounds; Hour/Minute/Second precision plus full time bounds; unavailable cells are blank, navigation disables at limits, invalid submits are rejected; layer switches clip, scale and slide with outgoing layers excluded from hit testing. The year snapshot later had to refresh `childrenView_` immediately for first-frame state, and deterministic animation-clock regressions were added.

###chapter: DrawSurface / VectorGeometry: drawing and vector resources

**Idea provided by the community**: self-drawn UI should not make every app repeat background/content/overlay layers, state transitions and hit testing; vector support also should not imply declarative UI.

**Official implementation**: `DrawSurface` offers imperative C++ layers, five `VisualState` fills, direct current-to-target blending, rectangle/rounded/ellipse/line/polyline/polygon/path/text/image/custom layers and shared hit geometry through `InputLayers`. `VectorGeometry` provides SVG path-data parsing, normalized paths, Boolean operations and length queries.

**Improvement and boundary**: the official edition did not import the complete community timeline, designer, SVG hot compiler or declarative node tree. It kept only the imperative drawing-surface and vector-resource core, while ensuring providers cannot change clipping, hit testing or state interpolation.

###chapter: Professional controls: keep general capabilities, remove private composites

**Idea provided by the community**: real desktop apps need logs, code, terminal, hex, JSON, Markdown, image viewing, docking, Ribbon, diagrams and a WebView host, with APIs as independent from one application as possible.

**Retained by the official edition**: `LogViewer`, `CodeEditor`, `TerminalView`, `HexView`, `JsonViewer`, Markdown/Editor, `ImageViewer`, `DockingManager`, `RibbonBar`, `DiagramCanvas` and the WebView2 host adapter.

**Removed or deferred**: PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are private/highly composite strategies and are not official mainline API. FileExplorer became a separately planned ZExplorer-style extension. The official edition also fixed inline code, DiagramCanvas text padding/alignment, and CodeEditor current-line versus selection colours.

###chapter: Declarative companion and tools (development branch)

Thank you to **whrct22（gitee）** for the [ZufyUI community fork](https://gitee.com/whrct22/ZufyUI) (MIT). The reference revision was `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`. Earlier chapters describe the choices made for each historical release.

We ported and adapted the `zufyui.ui.v1` format, modules, tokens, responsive layout, ViewModel bindings, commands and hot reload. Community work also informed the editor, live preview, MCP inspection and the backup and migration model for settings. We integrated selected work through optional headers and separate tools, keeping the imperative widgets independently usable.

###chapter: Core and tooling boundaries

- **Windows 7/8/11 multi-backend fallback**: explicitly deferred; ordinary Direct2D, software DC and GDI/DIB routes are not mixed into the current modern composition mainline.
- **Community StyleManager / Design scopes**: the official edition keeps one three-layer StyleProvider rather than maintaining two style systems.
- **The full IDE/MCP/code-generation toolchain**: not merged as runtime library API.

###chapter: Quality improvements and giving back

The relationship is not one-way. While auditing what to adopt, confirmed community issues were recorded in `docs/community-feedback.md` for later upstream issue reports.

**Confirmed feedback item**: community `IDataObject::SetData` did not release `STGMEDIUM` when `fRelease=TRUE` on unsupported-format or `tymed`-mismatch error paths. That violates the Windows COM ownership contract and can leak HGLOBAL. The official port funnels every branch through release handling, including supported-format, storage mismatch, invalid handle and lock failure paths.

**v2.1.1 two-way fix**: after the official issue was reported, the community fork fixed this boundary in commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`. In v2.1.1 the official edition reviewed that fix, shaped it as function-scoped RAII and added independent assertions for null `FORMATETC`, `tymed` mismatch, undersized buffers, `fRelease=FALSE` and the success path. Thank you, **whrct22（gitee）**, for the quick fix and continued community feedback (<https://gitee.com/whrct22/ZufyUI>, MIT).

**Further hardening after adoption**: message-stack keep-alive fixes nested-modal UAF; windows leave the registry before destruction callbacks; Flyout connects its clock before showing, PathPicker disables fade-in and drives dragging directly; DatePicker refreshes snapshots immediately; every core fix comes with real regression assertions rather than “it compiles”.

###chapter: Sources, licence and acknowledgement

> **Referenced project**: ZufyUI community fork maintained by whrct22（gitee）: <https://gitee.com/whrct22/ZufyUI>.
>
> **Licence**: MIT. The community fork carries the upstream MIT licence (`Copyright (c) 2026 zhc9968`); this project preserves that licence and records sources in `LICENSE` and `THIRD_PARTY_NOTICES.md`.
>
> **Early commit**: the v1.27.3 popup work corresponds to `33c9d7e8c1608f850b6bb31da1692084a71a5721`; the v2.1.0 sync reviewed the community mainline at audit time rather than importing one monolithic commit.
>
> **Acknowledgement**: thank **whrct22（gitee）** for maintaining the community fork, mapping a large range of desktop UI scenarios and sharing the ideas publicly. The official edition keeps attribution; where this description and repository history differ, `THIRD_PARTY_NOTICES.md` and the community repository history are authoritative.
