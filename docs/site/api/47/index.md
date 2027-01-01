Window 在每次正式合成前预遍历完整 PaintPlan，以稳定元素 ID、revision、累计矩阵、裁剪和绘制顺序比较上一帧；内容、尺寸、变换、增删或覆盖顺序变化时生成旧范围 ∪ 新范围的多个候选脏区，再与外部请求、焦点、Tooltip、Overlay 的独立范围一起规划。局部模式会规范化出至多 `maxDirtyRects` 个互不重叠的物理像素矩形，分别恢复背景后单次重放场景，并通过一次 `Present1` 提交全部矩形；没有可见变化时可跳过 Present。

```cpp
enum class PresentDamageMode : uint8_t {
    FullFrame = 0,
    TrackOnly,
    SkipUnchanged,
    PartialWhenSafe
};
struct PresentDamagePolicy {
    PresentDamageMode mode = PresentDamageMode::FullFrame;
    uint32_t maxDirtyRects = 4;
    float fullRepaintAreaRatio = 0.60f;
    bool allowAcrylicContentPartial = false;
};
struct PresentDamageStats {
    uint64_t framesScheduled = 0;
    uint64_t framesSkippedNoDamage = 0;
    uint64_t framesFull = 0;
    uint64_t framesPartialAccepted = 0;
    uint64_t fullFallbacks = 0;
    uint64_t dirtyRectsPredicted = 0;
    uint64_t dirtyRectsSubmitted = 0;
    uint64_t pixelsComposed = 0;
    uint64_t pixelsDeclaredDirty = 0;
    uint64_t presentRetries = 0;
    uint64_t fallbackLayout = 0;
    uint64_t fallbackTheme = 0;
    uint64_t fallbackAnimation = 0;
    uint64_t fallbackFullRequest = 0;
    uint64_t fallbackRetry = 0;
    uint64_t fallbackFocus = 0;
    uint64_t fallbackMode = 0;
    uint64_t fallbackAreaRatio = 0;
    uint64_t fallbackCustomRender = 0;
    uint64_t fallbackNoDamage = 0;
    uint64_t fallbackOverlay = 0;
};
static void SetDefaultPresentDamagePolicy(const PresentDamagePolicy& policy);
static PresentDamagePolicy GetDefaultPresentDamagePolicy();
void SetPresentDamagePolicy(const PresentDamagePolicy& policy);
void ResetPresentDamagePolicy();
bool IsPresentDamagePolicyOverridden() const;
PresentDamagePolicy GetPresentDamagePolicy() const;
PresentDamageStats GetPresentDamageStats() const;
void ResetPresentDamageStats();
void RequestFullRedraw();
void RequestPresentDamage(const Rect& rect);

#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
void SetPresentDamageDebugOverlay(bool enabled);
bool GetPresentDamageDebugOverlay() const;
void SetPresentDamageDebugOverlayColor(Color color);
Color GetPresentDamageDebugOverlayColor() const;
#endif
```

###block_green_start
**推荐**

- 默认先用 `FullFrame`；确认全局 Overlay 已按范围声明、Tooltip 几何正常且没有非阻塞 Present 依赖后，为窗口设置 `PartialWhenSafe`。应用级默认用静态 `SetDefaultPresentDamagePolicy`，未设置窗口策略时它直接驱动实际呈现路径；单个窗口可用 `SetPresentDamagePolicy` 覆盖并用 `ResetPresentDamagePolicy` 恢复继承。
- Acrylic 的模糊背景是独立表面；仅当窗口显式设置 `allowAcrylicContentPartial = true` 时，前景内容才允许局部 Present。需要保留强制整窗路径时直接调用 `RequestFullRedraw()`。
- 正常元素树的 `bleed + shadow extent` 不论是否启用离屏缓存都会进入 PaintPlan。重写 `RenderContent()` 并绕过基类元素树时，首帧后会固定整窗并计入 `fallbackCustomRender`；若仍调用基类但额外直接绘制，每次改动都要用 `RequestPresentDamage(Rect)` 报告旧范围 ∪ 新范围的客户区 DIP 区域，范围无界或无法证明完整时调用 `RequestFullRedraw()`。
- 自绘复合控件内的局部变化可调用 `RequestRepaint(Rect)`，坐标与 `GetArrangedRect()` 相同；窗口会映射祖先变换与裁剪，并保留同一元素的不同局部范围。普通控件状态变化继续用无参 `RequestRepaint()`；同帧先发生整元素重绘后，后续局部提示不能把它缩小。`RequestPresentDamage(Rect)` 连续调用也会保留各次独立范围。
- 通过 `GetPresentDamageStats()` 观察 `framesFull / framesPartialAccepted / framesSkippedNoDamage / dirtyRectsPredicted / dirtyRectsSubmitted / pixelsComposed / pixelsDeclaredDirty` 与各 `fallback*` 分项。Demo 的“窗口属性 → 渲染与转场”可直接切换策略与实验紫色叠层；紫色分别标记当前帧的真实更新区域。
###block_green_end

###block_orange_start
**警告**

- `maxDirtyRects` 小于 1 时按 1 处理。每个候选范围转为物理像素并外扩 1px 保护抗锯齿边缘；重叠范围会合并，候选数仍超限时按包含后续相交吸收的最终增面积合并。最终矩形占客户区的总面积达到 `fullRepaintAreaRatio` 时回退整窗；`<= 0` 或非有限值禁用阈值，大于 `1` 按 `1` 处理，命中计入 `fallbackAreaRatio`。单帧超过 64 个独立候选时采用保守包围矩形规划，避免在 UI 线程上执行大规模组合搜索，因此可能更容易触发面积回退。
- `dirtyRectsPredicted` 累计最终真实规划矩形数，`dirtyRectsSubmitted` 累计成功 Present 的矩形数；`pixelsDeclaredDirty` 与 `pixelsComposed` 在成功提交后分别累计声明/合成面积。`framesFull` 与 `framesPartialAccepted` 只统计成功呈现的帧。
- 首帧或交换链重建后的未确认基线、主题切换的首个整窗事务、显式整窗请求、Present 重试/设备状态恢复、非阻塞 Present、窗口拖动/缩放、未声明范围的 `DrawOverlay` 与调试高亮仍会整窗提交；无界 Overlay 退订或变为有界时也会先整窗清除其未知旧像素。主题切换只保留这一帧整窗，后续恢复局部呈现。范围式 `DrawOverlay` 与活动 Tooltip 使用各声明的范围和旧范围做局部 Present。`EnsureSwapBackBuffer`、`EndDraw` 或 `Present1` 失败都会保留“下次成功提交前必须整窗”的需求；重试、遮挡和设备重建不能清掉它，只有成功提交才解除。
- `RequestPresentDamage(Rect)` 只记录客户区 DIP 范围，不代替重绘场景；直接绘制必须服从当前活动裁剪并在该范围内重画完整内容。它只接受之后的视觉变化，已经画在交换链上的旧像素不会被追溯清除，所以提交变化前必须同时报告旧范围和新范围。多个局部矩形通过几何遮罩单次重放，`RenderContent()` 与 `DrawOverlay` 仍每帧各调用一次；自定义自绘若在局部路径主动 `Clear`、读取目标旧像素或使用依赖目标内容的混合模式，应改用完整帧。
- `SkipUnchanged` 仅在 `Backdrop::None` 使用；`PartialWhenSafe` 对 Acrylic 需要显式 opt-in。关闭实验紫色叠层会触发一次整窗重绘，用于清除已写入交换链的紫色像素。
###block_orange_end

- **`版本`**：`v2.4.1` 新增 PaintPlan/DamagePlan 局部 Present、无变化跳过、统计策略、强制整窗与实验脏区叠层 API；`v2.4.2` 补齐应用默认策略生效、面积阈值回退、未缓存阴影/自绘边界、Present 事务失败恢复与 `RequestPresentDamage()`；`v2.5.0` 新增范围式 Overlay、Tooltip/Combo 旧∪新范围、`RequestRepaint(Rect)`、只登记叶子动画末帧与主题单次整窗事务；`v2.5.1` 启用默认 4 个多脏矩形、几何遮罩单次重放、多 RECT `Present1`、最终规划面积阈值与成功提交统计，并补齐交换链基线、缓存失败和透明被动 hover 边界。