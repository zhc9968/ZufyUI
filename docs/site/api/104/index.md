###block_green_start
**推荐**

- 非矩形区域用 HitShape；自定义绘制表面用 InputLayers 把 Hover/Press/Wheel/触摸走统一栈。
###block_green_end

###block_orange_start
**警告**

- Modal 层在区域外仍返回 blocked；透明背景不等于可以通过下层。
###block_orange_end

###block_red_start
**错误**

- 不可见、禁用或被裁剪掉的部分不能继续命中；绘制形状与命中形状必须是同一份几何。
###block_red_end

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