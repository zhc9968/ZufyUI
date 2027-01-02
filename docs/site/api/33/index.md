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