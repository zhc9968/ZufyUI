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