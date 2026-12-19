> v2.1.0 按社区版八层合并计划吸收了纯 C++ 指令式能力。没有引入声明式 JSON UI、ViewModel、数据绑定表达式、设计器、响应式布局或旧 Windows 渲染回退。
>
> **最近一次社区参考与致谢**：本章 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等能力的规划、接口形状和交互参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支：<https://gitee.com/whrct22/ZufyUI>（MIT）。没有整包照搬，均按官方主线重新审核为纯指令式实现。感谢 whrct22（gitee）的贡献；完整来源见 `THIRD_PARTY_NOTICES.md`。

## Flyout / RichToolTip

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

## 输入命中与输入层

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

## 数据、表单、专业控件与绘制

- `ViewDataSource` / `DataGrid` 支持同步行与异步分页、来源列顺序、排序筛选、编辑历史、CSV 导入导出和 Flyout 单元格编辑；不会自动绑定 ViewModel。
- `ZufyUIWidgets.h` 新增日期时间、颜色、快捷键、搜索、标签、通知、分页、评分、骨架、步骤、导航与表单控件；`ZufyUIWindowTool.h` 新增 `SystemTray`、`FormField`、`PathPicker`、`FileDropZone`。
- `InfoBar` 与 `Notification` 默认隐藏；`ShowMessage` 后才显示内容与可选的关闭叉。关闭叉无常态背景，只从透明渐变到当前提示色加深；鼠标按下立即关闭，不再显示独立按下色。`SetClosable(false)` 可完全隐藏并禁用关闭能力；`Notification` 不再额外叠加第二套外部关闭按钮。
- `Breadcrumb` 按 ZExplorer 地址栏结构移植并去文件系统耦合：Surface 底、Border 描边、3 DIP 内边距、6 DIP 圆角、默认 Home 图标、路径段、`›` 分隔符、单段 180 DIP 上限与中间省略、按可用宽度生成的 `...` 完整路径菜单，以及右侧空白编辑区。`SetPathCodec` 注入“路径语言文本 ↔ 路径段”的解析与格式化函数；`SetLeadingIcon` / `SetLeadingText` 可替换最左端图标或文字；`SetEditable(false)` 关闭空白区点击编辑。地址段只触发 `Navigate`，点击空白才 `BeginEdit` 并全选；回车提交、Esc 取消，`SetPathValidator` 注入文件系统或业务校验，`ValidationFailed` / `IsError()` / `ValidatePath()` 公开错误态。
- `PathPicker` 是 Card 组合：标题可定制，编辑框与右侧白色方形按钮等宽对齐；默认路径始终直接调用已有 `FileDialog` Shell 文件/文件夹 API，支持拖入，按 `Mode` 与 `SetFilesystemValidation` 动态显示错误态并按需显示取消/应用。校验结果由 `ValidationError::{None, Empty, InvalidCharacters, NotFound, TypeMismatch, IoError}` 精确区分，分别显示空值、非法字符、路径不存在、目标不是文件/文件夹、无法访问；`SetAllowEmpty(true)` 可把空值视为有效，供调用方走自己的特殊分支。`ValidatePath` / `DescribeValidationError` 可在提交前验证任意候选值，`GetValidationError` / `GetValidationMessage` 返回当前值状态。文本输入校验延迟 300ms 防抖，外部选择/程序化设置保持立即校验。`SetOptions` 把文件、文件夹、过滤器与多选策略交还调用方，`SetPicker` 仅用于调用方策略注入或测试。`ShowDropFlyout` 复用同一组 PathPicker 内容控件，但不再追加 Flyout 标题栏或 Card 外壳；零外边距的内容表面整块都是拖放目标，保持置顶、失焦不关闭，且取消淡入以避免第二次打开停在半透明；空白区域拖动由鼠标消息直接驱动。取消/应用都会直接关闭浮层，并用 `ShowActivate(ActivateMode::All)` 把主窗口恢复到前台。
- `DatePicker` 默认显示紧凑日期按钮，点击后打开完整三层选择器：星期标题与 6×7 日期网格、4×3 月份预览、按 12 年分页的年份预览；点击年月标题逐层切换，左右按钮在当前层级翻页，选中日期后提交并关闭。月/年/日格子按 Grid 轨道填充，不会沿用按钮默认宽度而把后两列裁出弹层。三层结构和数据仍由 DatePicker 自己维护；年视图左右切换 12 年页时仿照 PageHost 的矩阵转场，用旧页快照与新页并行整页滑出/滑入；年视图再次点击年份标题会进入年份输入页：标题在顶、输入框横向撑满并在中间区域垂直居中，底部的取消/应用按钮靠右紧凑排列，取消为中性色、应用为强调色，输入越界时拒绝提交并显示错误态。进入月/年概览时新层缩放 `1.16 → 1`、旧层同步缩小淡出，从年/月返回明细时新层 `0.82 → 1`、旧层扩大淡出，打开选择器从 `0.92 → 1`；所有转场裁剪在各层内边界，文字不会绘制到 Flyout 阴影上。按钮背景和内部文字使用同一真实透明度，退场层在转场期间禁用命中，不会挡住新层点击；全部由 Flyout 窗口自身时钟推进。
- `SetSelectionPrecision` 支持只选到 `Year` / `Month` / `Day`；对应显示文本和提交行为会收束到该精度。`SetDateLimits` / `SetMinDate` / `SetMaxDate` 同时覆盖年、月、日边界：不可选的日期、月份、年份会透明留空，翻页按钮在边界处禁用，程序化 `SetDate` 与年份输入都会夹到允许范围。`ShowMonthView / ShowYearView` 仍可直接进入对应预览。
- `TimePicker` 默认显示紧凑时间按钮，点击后在 `Flyout` 中用大号时间预览和按精度显示的等宽时/分/秒编辑框；“现在 / 取消 / 应用”三等分底部一行，前两者使用普通半透明中性色，应用使用强调色。`SelectionPrecision::{Hour, Minute, Second}` 支持只选到时、分或秒；`SetTimeLimits / SetMinTime / SetMaxTime` 覆盖完整时分秒上下限。不可用或越界字段立即进入错误态，预览显示“无效时间”，“应用”禁用并拒绝提交，修正后即时恢复。
- `ColorPicker` 的色卡、HEX 与通道行以及 `TagInput` 的标签网格会服从有限父宽度，不再把表单横向撑出滚动区。
- `TextEdit` 滚轮只在自身仍有滚动余量时消费，到边界后返回 false 让外层 `ScrollViewer` 接续。`CodeEditor` 将关键字、字符串、数字和注释分色，当前行约 10% 强调色、选区约 30%，并监听主题变化重算。
- `ZufyUIProfessional.h` 提供 `LogViewer`、`CodeEditor`、`TerminalView`、`HexView`、`JsonViewer`、Markdown/Editor、`ImageViewer`、`DockingManager`、`RibbonBar`、`DiagramCanvas` 与 WebView2 宿主适配。`FileExplorer` 作为 ZExplorer 风格独立扩展登记在 TODO；`PropertyGrid`、`VirtualTreeGrid`、`Timeline`、`DiffViewer`、`CommandPalette`、`CommandBar` 已从官方库移除。
- `MarkdownView` 解析行内代码、反引号转义、强调、链接、标题、引用、列表和代码围栏；`DiagramCanvas` 节点文本默认水平/垂直居中，并通过 `SetNodeTextPadding` / `SetNodeTextAlignment` 调整。
- `DrawSurface` 的图层只由 C++ 结构与方法创建；每个图层有五种 `VisualState` 填充，状态切换按当前值直接混合到目标值，绘制与命中使用同一形状。
- `ZufyUIVector.h` 提供归一化路径包、SVG path data 解析、几何并/交/异或/排除组合与长度查询；它只作为矢量图片资源，不承载界面结构。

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