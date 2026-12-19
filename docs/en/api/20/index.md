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