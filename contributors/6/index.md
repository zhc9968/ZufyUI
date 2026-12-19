**社区提供的思路**：控件命中不应只有矩形。透明像素、圆角、椭圆、多边形以及叠加层都需要参与输入路由；模态层、观察层和穿透层不能由调用方临时猜。

**官方版落地**：`HitShape` 支持圆角、椭圆、多边形、Direct2D 几何与 alpha 蒙版；`InputLayers` 在 UI 线程管理 `Modal/NonModal/PassThrough/Observe/Custom` 等策略，并接入 `DrawSurface` 的 Hover/Down/Up/Cancel。

**官方版改进**：强调绘制与命中共享同一局部 DIP 几何和裁剪边界；模态层在区域外仍返回 blocked；不可见、禁用、退场页面不参与命中。这样不是只增加“形状类”，而是把绘制、裁剪、路由和生命周期统一到同一契约。