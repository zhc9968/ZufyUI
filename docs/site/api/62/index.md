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