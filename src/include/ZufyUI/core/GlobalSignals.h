#pragma once
#include "ZufyUI/core/Typography.h"

namespace ZufyUI {

    class UIElement;  // 前向声明
    class TabView;

    namespace UIZSignals {
        // 叠加绘制（参数：所属窗口, 渲染目标）。订阅者必须按窗口过滤，避免把 A 窗口的弹层画到 B 窗口。
        inline ZSignal<Window*, ID2D1RenderTarget*> DrawOverlay;

        // 全局鼠标按下（参数：所在窗口, x, y，单位 dip）
        inline ZSignal<Window*, float, float> GlobalMouseDown;

        // 窗口失去激活（失活或最小化），参数为失活的窗口
        inline ZSignal<Window*> WindowDeactivated;
    inline ZSignal<Window*> WindowActivated;   // 任一窗口被激活（弹窗据此在 owner 激活时改挂为子窗口）

        // 控件请求/释放鼠标捕获（参数：所属窗口, 控件）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*, UIElement*> ElementCaptureRequest;
        inline ZSignal<Window*, UIElement*> ElementCaptureRelease;

        // 重绘请求（参数：所属窗口, 控件）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*, UIElement*> RepaintRequest;

        // 布局失效（参数：所属窗口）。已挂载控件走 Window 直接路由，这里是无窗口时的兜底。
        inline ZSignal<Window*> LayoutInvalidated;

        // 渲染设备资源被丢弃/重建（设备丢失、DPI 变化、窗口销毁等）。
        // 订阅者应清掉自己按渲染目标/设备缓存的东西（如 ImageManager 的图像位图缓存）。
        inline ZSignal<> DeviceReset;

        // 亚克力/材质参数发生变化时触发：所有窗口重新应用背景（重建 DComp 效果图 / 重绘）。
        // 应用改完 Window::Acrylic* 参数后，调用 Window::SetBackgroundParams(Backdrop::Acrylic, Window::AcrylicParams) 或直接 Fire 本信号。
        inline ZSignal<> ReloadAcrylic;

        // 库内部错误（窗口/菜单/合成后端/设备创建失败等）——应用可订阅以提示或兜底。
        // 参数为可读错误描述。库仍按原语义返回失败（不抛异常、不改变控制流）。
        inline ZSignal<const std::wstring&> Error;

        // 主题变化（参数：nullptr = 应用级主题变了；否则为某个窗口的主题变了）。
        // 订阅者应让离屏缓存失效并重绘（颜色被烤进了缓存位图）。
        inline ZSignal<Window*> ThemeChanged;
        // 请求“把当前主题重新套用到可见子树”（页面/标签切换后，新出现的控件需要套用主题）
        inline ZSignal<Window*> ThemeReapply;
        // StyleProvider 热切换或失效（参数为窗口；nullptr 表示应用级变化）。
        inline ZSignal<Window*> StyleChanged;
    }


} // namespace ZufyUI
