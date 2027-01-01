Window 在每次正式合成前预遍历完整 PaintPlan，以稳定元素 ID、revision、累计矩阵、裁剪和绘制顺序比较上一帧；内容、尺寸、变换、增删或覆盖顺序变化时生成旧范围 ∪ 新范围的脏区。局部模式只清理并重放经过裁剪的脏矩形，再通过 `Present1` 提交；没有可见变化时可跳过 Present。

```cpp
enum class PresentDamageMode : uint8_t {
    FullFrame = 0,
    TrackOnly,
    SkipUnchanged,
    PartialWhenSafe
};
struct PresentDamagePolicy {
    PresentDamageMode mode = PresentDamageMode::FullFrame;
    uint32_t maxDirtyRects = 1;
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
- 自绘复合控件内的局部变化可调用 `RequestRepaint(Rect)`，坐标与 `GetArrangedRect()` 相同；窗口会映射祖先变换与裁剪并合并旧范围。普通控件状态变化继续用无参 `RequestRepaint()`。
- 通过 `GetPresentDamageStats()` 观察 `framesFull / framesPartialAccepted / framesSkippedNoDamage / pixelsComposed` 与各 `fallback*` 分项。Demo 的“窗口属性 → 渲染与转场”可直接切换策略与实验紫色叠层；紫色只标记当前帧真实更新区域。
###block_green_end

###block_orange_start
**警告**

- 当前实现每次至多提交一个合并后的物理脏矩形；`maxDirtyRects` 为后续多矩形规划预留。`fullRepaintAreaRatio` 已生效：合并后的物理脏区占客户区比例达到该阈值时回退整窗；`<= 0` 或非有限值禁用阈值，大于 `1` 按 `1` 处理，命中计入 `fallbackAreaRatio`。
- 首帧、主题切换的首个整窗事务、显式整窗请求、Present 重试/设备状态恢复、非阻塞 Present、窗口拖动/缩放、未声明范围的 `DrawOverlay` 与调试高亮仍会整窗提交；主题切换只保留这一帧整窗，后续恢复局部呈现。范围式 `DrawOverlay` 与活动 Tooltip 使用旧范围 ∪ 新范围做局部 Present。`EnsureSwapBackBuffer`、`EndDraw` 或 `Present1` 失败都会保留“下次成功提交前必须整窗”的需求；重试、遮挡和设备重建不能清掉它，只有成功提交才解除。
- `RequestPresentDamage(Rect)` 只记录客户区 DIP 范围，不代替重绘场景；直接绘制必须服从当前活动裁剪并在该范围内重画完整内容。它只接受之后的视觉变化，已经画在交换链上的旧像素不会被追溯清除，所以提交变化前必须同时报告旧范围和新范围。
- `SkipUnchanged` 仅在 `Backdrop::None` 使用；`PartialWhenSafe` 对 Acrylic 需要显式 opt-in。关闭实验紫色叠层会触发一次整窗重绘，用于清除已写入交换链的紫色像素。
###block_orange_end

- **`版本`**：`v2.4.1` 新增 PaintPlan/DamagePlan 局部 Present、无变化跳过、统计策略、强制整窗与实验脏区叠层 API；`v2.4.2` 补齐应用默认策略生效、面积阈值回退、未缓存阴影/自绘边界、Present 事务失败恢复与 `RequestPresentDamage()`；`v2.5.0` 新增范围式 Overlay、Tooltip/Combo 旧∪新范围、`RequestRepaint(Rect)`、只登记叶子动画末帧与主题单次整窗事务。