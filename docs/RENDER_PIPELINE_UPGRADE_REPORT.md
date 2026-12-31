# ZufyUI 渲染管线升级与技术评估报告

> 报告日期：2026-12-31  
> 当前发布基线：`v2.3.8`（commit `74acc7a`）  
> 当前工作区：`integration/community-imperative`，应用级缓存策略补充提交 `35ab08e` 尚未推送  
> 状态说明：文中“已实测 / 已发布 / 已实现未发布 / 计划中 / 预期目标”严格区分；预期数据不是实测结果。

## 1. 执行摘要

ZufyUI 这一轮性能工作要同时处理三个不同层级的问题：

1. **逐元素离屏缓存的生命周期**：避免访问过的控件位图永久保留。
2. **窗口内容表面的每帧提交**：减少无意义的整窗绘制、整窗 Present 和 DWM 合成工作。
3. **DWM / Acrylic 的实时合成成本**：它属于系统合成器工作，不是 ZufyUI 自己的逐元素缓存能直接控制的成本。

截至已发布的 `v2.3.8`（commit `74acc7a`），已经落地并发布：

- 逐元素缓存软预算、离屏宽限、LRU 淘汰、统计与强制裁剪；
- 隐藏、最小化、DWM cloak 窗口的帧时钟暂停。

本地未推送补充提交 `35ab08e` 另外增加了应用默认、窗口覆盖优先、恢复默认与覆盖状态查询 API；它们不能算在已发布的 `v2.3.8` 中。

工作区已落地下一阶段的基础呈现 API（`PresentDamagePolicy` / `PresentDamageStats` / `RequestFullRedraw`）、稳定元素 ID/revision、正式绘制前 PaintPlan 预遍历、保守 Direct partial、保守 SkipUnchanged 和 PresentTransaction 状态。`FullFrame`、`TrackOnly`、显式窗口级 `SkipUnchanged` 与受严格条件限制的 `PartialWhenSafe` 已进入行为路径；多脏矩形、增量 PaintPlan 仍未完成。Acrylic 内容表面已提供显式 `allowAcrylicContentPartial` opt-in，默认关闭。

这些改动主要降低“长页面访问过大量缓存控件”后的显存/内存累积，并避免隐藏窗口继续出帧；它们**不会显著降低正常可见窗口的 Acrylic DWM GPU 成本**。因此任务管理器截图中出现 ZufyUI GPU 10.8%、DWM GPU 40.5% 时，`v2.3.8` 没有明显改善是符合架构预期的。

下一阶段最终确定的架构不是新增一张全窗 canonical 纹理，而是：

```text
统一 PaintPlan
→ 保守 DamagePlan
→ 直接在当前交换链后缓冲的脏区内完整重放
→ PresentTransaction 状态机
```

配套优化顺序：

1. 先实现保守 damage 规划、状态机和 `RequestFullRedraw()`，不做像素行为变化；
2. 优先启用 `SkipUnchanged`：确定无像素变化时跳过绘制与 Present；
3. 再逐窗 opt-in `PartialWhenSafe`；
4. 之后根据 profiling 做增量 PaintPlan / damage 子树跳过；
5. atlas、CommandList、通用 DComp 多视觉层只作为有数据支撑的条件性优化。

最终路线是**显存中性的 direct partial**，不是每窗口额外增加 31.64 MiB（4K）的 canonical 全窗表面。

---

## 2. 更新前：原渲染方案

### 2.1 窗口与合成结构

原窗口结构由三部分组成：

```text
DComposition rootVisual_
├─ Acrylic：rootVisual_ 自身的 HostBackdropBrush + 效果链
├─ Mica：独立 wallpaperVisual_ 静态壁纸层
└─ contentVisual_
   └─ 交换链内容表面（ZufyUI 自己的 Direct2D 场景）
```

相关实现：

- 交换链与内容视觉创建：[Window.h](C:/project/ZufyUI/src/include/ZufyUI/core/Window.h)
- Acrylic/Mica 背景更新：`Window::UpdateDCompBackdrop`
- 内容交换链：`CreateSwapChainForComposition` + `DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL`

职责边界：

- ZufyUI 绘制的是 `contentVisual_` 对应的内容表面；
- Acrylic/Mica 是内容表面之外的独立 DComp 视觉层；
- DWM 负责把背景效果、内容表面、窗口边框/阴影、其他窗口及桌面一起合成为最终屏幕。

### 2.2 每帧渲染管线

更新前，有渲染工作时每帧大致执行：

```text
AdvanceFrame
  布局检查
  主题重套
  动画推进
  活跃动画收集

RenderFrame
  DrawDirtyCaches：预处理可见缓存
  BeginDraw
  Clear：清除整个后备缓冲
  RenderContent：遍历并绘制完整可见场景
  UIZSignals::DrawOverlay
  DrawFocusAndTooltip
  EndDraw
  Present1(DXGI_PRESENT_PARAMETERS 为空)：整窗 Present
```

核心事实：

- 每帧都会清空整个内容表面；
- 没有 content-surface damage 元数据；
- `Present1` 没有 `pDirtyRects`；
- 任一普通视觉变化都可能触发整窗 Clear、完整场景提交与整窗 Present；
- 定时器续帧和外部 `WM_PAINT` 都通过窗口失效/消息循环驱动，没有独立的“内部请求一帧”令牌。

### 2.3 逐元素缓存更新前的问题

控件使用 `ID2D1Bitmap1 cacheBitmap_` 缓存静态外观。更新前：

- 首次离屏不分配新缓存：已由 v2.3.2 优化；
- 已经可见并创建过缓存的元素滚出视口后不会回收；
- 没有窗口级预算、离屏宽限、LRU、统计和强制裁剪；
- 长页面访问过的缓存总量接近“所有访问过的元素”，而不是当前视口工作集。

### 2.4 自动尺寸与数据视图更新前的同类问题

数据视图原有：

- 自动列宽按当前可见范围采样；
- 滚动后可见行变化会引起列宽变化；
- 列宽变化进一步清空全部自动行高缓存，使离屏行回退默认高度；
- 最终表现为 TableView 滚动过程中列宽跳动、行高变化和可视范围抖动。

另外，更新前的任意内容、异步失败态、异步响应边界和结构增删重映射也不完整。

---

## 3. 已完成并发布的更新

### 3.1 `v2.3.7`：数据视图稳定性

提交：

- `f3c046c`：自动尺寸、任意内容、异步失败态；
- `4bab15e`：DSH 审核后的 P0/P1 修复；
- `7daa9bb`：发布提交。

主要改动：

- ListView / TableView / TreeView 自动行高、自动列宽、限制、padding、显式重算；
- 自动列宽使用固定采样集合，默认前 128 行，`0` 为全量；
- 自动行高滚动锚点补偿与定位后重算；
- 任意单元格/节点内容 provider；
- 异步 batch 严格校验 `first`、行数、列数、每行列数；
- TreeView 减列清理陈旧内容、ListView 虚拟删行内容迁移、既有父级拒绝；
- 结构变化时任意内容与异步缓存重映射；
- 设备资源递归释放；
- 中英文 API 文档新增三个 v2.3.7 章节。

### 3.2 `v2.3.8`：缓存预算与可见性节能

提交：

- `4bf2ffc`：离屏缓存预算、DWM cloak；
- `74acc7a`：发布提交。

新增窗口 API：

```cpp
struct RenderCachePolicy {
    bool enabled = true;
    uint64_t byteBudget = 64ull * 1024ull * 1024ull;
    uint32_t offscreenGraceMs = 1200;
};

void SetRenderCachePolicy(const RenderCachePolicy&);
RenderCachePolicy GetRenderCachePolicy() const;
RenderCacheStats GetRenderCacheStats() const;
uint64_t TrimRenderCache();
```

行为：

- 默认每窗口 64 MiB 软预算；
- 当前帧可见缓存永不强制淘汰；
- 离屏超过 1200 ms 或预算不足时，按最久未可见优先淘汰；
- 离屏缓存淘汰不产生屏幕 damage，也不应触发 Present；
- `peakBytes / evictedBytes / evictions` 等统计可观测；
- 元素自身保存最近可见帧/时间，不另建裸指针注册表；
- 隐藏、最小化、DWM `DWMWA_CLOAKED` 时暂停帧时钟与动画推进。

明确未改变：

- Card 默认不缓存；
- 阴影质量与三种阴影模式；
- Provider 绘制语义；
- 默认 Fluent 外观；
- 正常可见窗口仍会为活跃动画整窗绘制和 Present。

### 3.3 工作区补充：应用级与窗口级缓存策略

本地提交 `35ab08e`，尚未推送。`v2.3.8` 已发布窗口级 `Set/GetRenderCachePolicy`、`GetRenderCacheStats`、`TrimRenderCache`；本节只新增以下应用级/覆盖语义 API：

```cpp
static void SetDefaultRenderCachePolicy(const RenderCachePolicy&);
static RenderCachePolicy GetDefaultRenderCachePolicy();

void ResetRenderCachePolicy();
bool IsRenderCachePolicyOverridden() const;
```

优先级：

```text
窗口覆盖 > 应用默认 > 内置默认
```

定向测试 `offscreen-cache-culling` 36/36 通过，包含应用默认继承、窗口覆盖优先、恢复默认和真实滚动后离屏淘汰断言。

### 3.4 工作区基础：呈现 damage 策略与整窗逃生舱

已加入基础类型与 API：

```cpp
enum class PresentDamageMode : uint8_t {
    FullFrame,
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

static void SetDefaultPresentDamagePolicy(const PresentDamagePolicy&);
static PresentDamagePolicy GetDefaultPresentDamagePolicy();
void SetPresentDamagePolicy(const PresentDamagePolicy&);
void ResetPresentDamagePolicy();
bool IsPresentDamagePolicyOverridden() const;
PresentDamagePolicy GetPresentDamagePolicy() const;
PresentDamageStats GetPresentDamageStats() const;
void ResetPresentDamageStats();
void RequestFullRedraw();
```

当前实现状态（工作区，尚未发布）：

- `FullFrame`：保持原整窗渲染；
- `TrackOnly`：只计算保守预测统计，仍整窗绘制与 Present；
- `PartialWhenSafe`：显式窗口级覆盖、`Backdrop::None`，或显式开启 `allowAcrylicContentPartial` 的 Acrylic 内容表面；无布局/主题/活跃动画/焦点/提示/全局 Overlay、同步 Present 时使用单物理脏矩形裁剪重画与 `Present1(pDirtyRects)`；其他情况整窗；
- `SkipUnchanged`：显式窗口级覆盖、`Backdrop::None`、无结构/主题/动画/焦点/提示/全局 Overlay、无 pending repaint 且同步非拖动时跳过 Draw 与 Present；其余整窗；
- `RequestFullRedraw()`：设置下一已确认整窗事务，提交完成前不会被普通帧清除；
- `UIElement::GetElementId()`：进程内单调 ID，元素销毁后不复用；
- `GetVisualRevision()`：RequestRepaint、InvalidateLayout、实际 Arrange 矩形变化递增；
- PaintPlan 预遍历：BeginDraw 前收集最终顺序、累计矩阵、clip、世界投影范围；
- PresentTransaction：RetryPending / Occluded / DeviceLost / FullRequired 状态，失败、遮挡、还原显示要求下一帧整窗；
- 最终 Release x64 完整验证 17,347 项 / 0 失败；其中 `test_controls` 586 项，`offscreen-cache-culling` 定向套件覆盖显式 None 背景小范围局部更新、无变化跳过以及 `RequestFullRedraw` 优先级。

---

## 4. 已实测性能数据

### 4.1 发布版本基线

| 指标 | `v2.3.6` | `v2.3.7` 实测（`7daa9bb`） | `v2.3.8` 实测（`74acc7a`） | 说明 |
|---|---:|---:|---:|---|
| Demo EXE | 3,791 KiB / 3,881,984 bytes | 4,018.5 KiB / 4,114,944 bytes | 4,025.5 KiB / 4,122,112 bytes | Windows 11，MSVC Release x64 |
| Working Set 均值 | 约 120–160 MB 历史区间 | 155.8 MB | 153.9 MB | v2.3.8 较 v2.3.7 本轮测量均值下降 1.9 MB，约 1.2%，不能视为普适保证 |
| Working Set 范围 | 历史区间 | 151.4–156.0 MB | 151.4–156.1 MB | 默认 1000×700 逻辑窗口，DPI 200%，即 2000×1400 像素，Acrylic，WebView2 未打开，8 s 后每 0.75 s 共 20 次采样 |
| Private Bytes 均值 | 未单独记录 | 177.9 MB | 177.9 MB | 与 Working Set 不是同一指标 |
| 完整自测 | 17,053（沿用旧基线） | 17,304 / 0 失败 | 17,316 / 0 失败 | `v2.3.8` 发布基线 `74acc7a`；不包含未推送 `35ab08e` 的新增断言。`35ab08e` 另有定向测试 36/36 |
| `test_async` | 7,045（旧版） | 7,127 | 7,127 | async 源规划、失败、非法响应 |
| `test_controls` | 543（旧版） | 543 | 555 | v2.3.8 新增缓存预算与回收断言 |
| `test_data_editing` | 100（v2.3.0） | 269 | 269 | 自动尺寸、任意内容、结构重映射 |
| 编译：热缓存准备 | 644 ms（v2.3.5 基线） | 614 ms | 620 ms | 单机单次基准，含正常波动 |
| 编译：PCH 单模块 | 10.41 s（v2.3.5 基线） | 6.625 s | 6.840 s | 同上 |
| 编译：干净 Core 探针 | 9.06 s（v2.3.5 基线） | 11.707 s | 11.284 s | 同上 |
| 编译：Widgets 聚合探针 | 12.89 s（v2.3.5 基线） | 17.028 s | 16.628 s | Core 聚焦探针较 Widgets 聚合探针少 32.1% 时间 |
| 文档站 | 318 HTML | 324 HTML | 326 HTML | 均 0 个内部链接缺失 |

`v2.3.8` 相对 `v2.3.7` 的 EXE 增加为：

```text
4,122,112 - 4,114,944 = 7,168 bytes ≈ 7 KiB
```

主要来自新增策略/统计/裁剪 API 与相关代码，不可能造成几十 MB 的异常增长。

### 4.2 任务管理器截图观测

用户提供的 `v2.3.8` 观察环境：

| 进程/指标 | 截图值 | 说明 |
|---|---:|---|
| ZufyUI.exe 内存 | 126.0 MB | 任务管理器口径，不等于 `WorkingSet64` 均值 |
| ZufyUI.exe CPU | 1.3% | 单点观测 |
| ZufyUI.exe GPU | 10.8% | 单点观测 |
| dwm.exe 内存 | 287.4 MB | DWM 为系统多个窗口共同服务，不能归因给 ZufyUI |
| dwm.exe GPU | 40.5% | 实时 Acrylic + 持续动画整窗合成的主要成本 |
| 系统整体 GPU | 52% | 单点观测，不应当作长期基准 |

截图场景中：

- 页面有多个不定态 ProgressRing；
- 不定态动画使窗口持续出帧；
- 每帧整窗 Clear、完整场景、整窗 Present；
- Acrylic 由独立 DVisual/效果链处理，但内容持续提交会让 DWM 持续处理该窗口；
- 缓存预算只影响离屏元素缓存，截图场景没有达到 64 MiB 离屏积压，不会产生明显变化；
- DWM cloak 暂停只在隐藏/最小化/cloaked 时生效，正常可见窗口不会触发。

因此这次截图不是 `v2.3.8` 失效，而是它解决的目标与 DWM 实时模糊成本不同。

---

## 5. 为什么必须继续更新

### 5.1 已更新部分解决的是“累积成本”

缓存预算解决：

- 长页面访问许多控件后，离屏缓存不断累积；
- 滚回视口时临时重建；
- 用户可通过应用默认/窗口覆盖自行调节预算。

它不解决：

- 静态小变化仍重画整窗；
- 一个 ProgressRing 仍驱动整窗 Present；
- 每帧多趟全树遍历；
- DWM 实时 Acrylic 模糊。

### 5.2 仍未解决的结构性瓶颈

- 每帧整窗 `Clear`；
- `Present1` 没有 damage 元数据；
- `RequestRepaint` 只记录元素指针，没有最终屏幕 damage；
- 绘制顺序、变换、裁剪、阴影和 Overlay 没有保守 PaintBounds 契约；
- `WM_PAINT/InvalidateRect` 同时承担内部续帧和外部整窗失效；
- Present 状态机只有 `WAS_STILL_DRAWING` 特殊处理；
- 动画帧仍多趟遍历完整树；
- 每帧大量临时样式解析、空覆盖查询、缓存维护和命令录制；
- 小缓存位图仍逐元素独立分配，没有 atlas/池化证明。

### 5.3 正确性优先于性能

渲染安全与正确性的底线：

- 任意 z-order 元素覆盖都必须正确；
- 父元素在子树后画的 Overlay 必须正确；
- 变换后的旧/新投影范围都必须处理；
- 透明、半透明、圆角、阴影、抗锯齿不能被破坏；
- 无法确定范围的自定义绘制必须整窗回退；
- Present 失败、遮挡恢复、resize/DPI、设备丢失不能漏画；
- 不能为了降低 DWM 数字默认关闭 Acrylic、降低阴影质量或改 Card 缓存策略。

---

## 6. 多方审核的关键结论

### 6.1 DSH 初审发现的正确性问题

已修复：

- 自动行高缺滚动锚点；
- TableView 行/列结构变化未完整重映射 content/async cache；
- TreeView 减列残留内容；
- ListView 虚拟删行内容错位；
- ListView 允许抢走已有父级元素；
- 异步 batch 未校验 first/count/cols；
- 稀疏源键规划在 gap=8 时合并成巨大区间；
- 设备资源只释放根节点。

仍有剩余项：

- TableView 正在进行中的异步抓取在结构修改时未统一取消并 generation 校验；
- TableView `cellSel_`、hover、`virtualCellText_` 等部分索引状态未统一重映射；
- ListView 非虚拟移动/交换/排序的索引元数据跟随不完整；
- 结构插入/删除/筛选/排序时的“保持首个可见稳定源行”锚点事务不完整；
- 禁用行内嵌套控件仍可能通过键盘焦点/UIA 激活；
- UIA COM/RPC 线程契约尚未完整验证；
- 同步 Provider 异常边界不一致；
- Mica 共享缓存只有一个槽，缺有界 LRU/最后窗口释放；
- 小位图 GPU 分配碎片未处理。

### 6.2 DSH 脏矩形审核

DSH 审核确认：

- `Present1` dirty rect 属于内容交换链表面，不是整个 HWND；
- Acrylic/Mica 是表面外视觉层，DWM 最终按 HWND 视觉树合成；
- 当前每帧整窗 Clear，不能只给 Present1 传矩形；
- 任意覆盖关系、矩阵变换、父 Overlay、Provider 任意绘制都必须纳入；
- `WAS_STILL_DRAWING`、Occluded、DeviceLost、resize 需要完整事务状态；
- 内部续帧和外部 `WM_PAINT` 必须解耦。

DSH 为防止多缓冲陈旧内容，推荐 canonical 全窗表面。该方案正确性保守，但：

- 4K 每窗口额外约 31.64 MiB；
- 每脏像素增加一次读 + 一次写；
- 不能替代可移动逐元素缓存；
- 对 Acrylic 背景失效无帮助；
- 全窗 fallback 时多一次全表面复制。

### 6.3 性能分析线程的最终批判

性能分析线程认为 canonical 不是唯一正确解，最终推荐：

```text
PaintPlan
→ DamagePlan
→ 当前交换链后缓冲内直接完整重画脏区
→ 可靠 PresentTransaction
```

理由：

- 当前脏区内每个像素都从场景状态完整生成，已满足 Present1 合同；
- 不需要读取上一帧或历史缓冲；
- 不需要额外全窗纹理；
- 只在同步、不可丢帧、最多一帧 in-flight 的模式启用 dirty Present；
- `BackbufferTargetLease` 负责当前 swapchain generation 的可写目标；
- 如果驱动测试证明 D2D 包装目标不能跨 Present 复用，再通过 lease 每帧/按索引取得，也不需要 canonical；
- canonical 只有在直接路径跨驱动正确性无法保证且其仍比整窗更便宜时，才作为内部可选后备。

---

## 7. 最终确定的渲染架构（目标架构，尚未实现）

### 7.1 总体数据流

```text
UI 线程 / renderLock
        │
        ├─ Layout
        ├─ Theme / Provider revision
        ├─ Animation
        │
        ▼
统一 PaintPlan
  - stable element ID / phase
  - global paint order
  - revision
  - cumulative transform matrix
  - effective clip AABB
  - conservative paint bounds
  - cache generation / target rect
  - Exact / Conservative / Unknown
        │
        ▼
DamagePlan
  - diff against last confirmed metadata
  - old/new projected bounds
  - additions/removals/order changes
  - non-overlapping dirty rectangles
  - unknown/global change → FullFrame
        │
        ├─ no output change → SkipUnchanged
        │
        ▼
Direct Frame Composer
  for each D:
     clip D
     Clear D
     replay all PaintPlan ops intersecting D in final order
  EndDraw
        │
        ▼
PresentTransaction
  - current back buffer lease
  - Present1(D)
  - retry/occlusion/device/resize state machine
  - only synchronous non-dropping mode allows partial
```

### 7.2 PaintPlan

完整渲染和局部重放必须消费同一份 PaintPlan。禁止维护“正式渲染一套顺序，damage 另写一套简化顺序”。

PaintPlan 至少包含：

- 稳定元素 ID 与 phase；
- 全局绘制顺序；
- 内容、状态、变换、裁剪、缓存 revision；
- 与 `ComposeImpl` 完全一致的累计世界矩阵；
- 累计裁剪区的根坐标 AABB；
- 保守绘制范围：
  - 阴影、bleed、描边、抗锯齿；
  - 缓存 bitmap 实际 target rect；
  - Provider/Overlay/自定义声明范围；
- 范围置信度：
  - `Exact`：库内已知有限范围；
  - `Conservative`：调用方显式声明；
  - `Unknown`：必须整窗回退。

跨帧只保留上一已确认画面的轻量元数据，保存 IDs、revisions、几何和统计；不保存裸元素、裸 cache bitmap 或不可重放命令。

### 7.3 DamagePlan

每个变化项产生初始种子：

- 任何内容/视觉状态改变：旧投影范围 ∪ 新投影范围（文字变短、图标缩小、内容消失时也必须清除旧像素）；
- 移动、缩放、旋转：旧投影范围 ∪ 新投影范围；
- 新增：新范围；
- 删除：旧范围；
- 裁剪收紧/扩大：旧可见与新可见范围；
- 顺序变化：受影响项旧、新范围；
- 缓存失效/重建：旧 target rect ∪ 新 target rect；
- 无变化：空 damage，不绘制、不 Present。

坐标处理：

```text
local bounds
→ 四角经完整累计矩阵变换
→ AABB
→ 与所有祖先 clip 求交
→ 根客户区 DIP
→ bufferPixels / clientDips 转物理像素
→ 外扩安全像素
→ 裁剪缓冲边界
```

规范化：

- 重叠/相邻矩形合并；
- 保证最终矩形互不重叠，避免半透明元素重复混合；
- 矩形数量、总面积、单项面积过大 → FullFrame；
- 未知任何一项 → FullFrame。

### 7.4 任意覆盖关系与 A/B/C 场景

规则：

> 永远不按元素自己的完整边界重贴。唯一允许写入的是最终 Damage Region `D`。

场景：

```text
绘制顺序：A（底）→ B 覆盖 A → C 覆盖 B
```

- 只有 A 变化：`D = D_A`；在 D 内按顺序重放 `A∩D`、`B∩D`、`C∩D`。
- B 未变化：B 只重贴 `B∩D`，绝不重贴整个 B。
- C 在 D 外原本覆盖 B：D 外完全不写，覆盖关系不变。
- C 与 D 相交：只写 `C∩D`，仍按后绘制覆盖 B。
- A、B 同帧都变：`D` 包含 `D_A ∪ D_B`；B 在其他区域的变化不会漏。
- 任意非父子、非兄弟、不同层覆盖：只要最终投影范围与 D 相交，就进入该 D 的重放集合。
- 遮挡不做简单剔除；透明、半透明、圆角、阴影都按真实顺序合成。

这同时消除了“重贴整个 B 把 C 覆盖坏”的风险。

### 7.5 Direct Frame Composer

局部路径：

```text
对每个互不重叠的 D：
  PushAxisAlignedClip(D)
  Clear(D 内内容底色)
  for op in final PaintPlan order:
      if op.projectedBounds intersects D:
          set op cumulative matrix
          clip to op.effectiveClip ∩ D
          execute op
  PopAxisAlignedClip
EndDraw
```

整窗路径：

```text
整窗 Clear
执行同一完整 PaintPlan
EndDraw
Present1(DirtyRectsCount = 0)
```

第一阶段不需要跨帧保留可执行 PaintPlan；每次只从当前场景状态生成当前 plan。跨帧保留的仅是上一已确认元数据，用来判断哪些输出像素变化。

### 7.6 PresentTransaction

状态至少包括：

```text
Idle
FramePrepared
FullRequired
PartialPrepared
RetryPending
Occluded
DeviceLost
ResizeRequired
```

规则：

- `DirtyRectsCount == 0` 表示整帧，不是无变化；
- 无变化不调用 Present；
- `WAS_STILL_DRAWING` 时保留未确认 damage，新变化合并；
- 只有真正确认提交后结算 damage；
- `SyncInterval=0`、`DO_NOT_WAIT`、`nonBlockingPresent_`、`inSizeMove_` 默认禁止 partial，走整窗；
- `DXGI_STATUS_OCCLUDED` 不空转，恢复时整窗；
- 隐藏、最小化、DWM cloak 期间暂停；恢复可见时必须进入 `FullRequired`，不能用旧 metadata 做 partial 或 SkipUnchanged；
- 设备丢失、交换链重建、resize、DPI 改变后整窗；
- `RenderNowSync` 保持同步可见语义，不能沿用非阻塞重试路径。

### 7.7 RenderTargetLease

`RenderTargetLease` 绑定：

- device generation；
- swapchain generation；
- 尺寸/DPI/像素格式；
- 当前可写后缓冲目标。

策略：

- 如果驱动测试证明 D2D bitmap 包装可在当前 swapchain generation 内跨 Present 复用，保留快速复用；
- 如果测试发现目标失效/内容异常，则按当前后缓冲索引或每帧重新取得；
- resize/device lost 时全部释放重建；
- 不以永久缓存固定 buffer 0 为前提设计上层的 damage correctness。

### 7.8 调度拆分与强制整窗

内部和外部失效必须分离：

- `ScheduleFrame()` / 显示时钟：只表示内部需要推进一帧，不携带“整窗失效”语义；
- 外部 `WM_PAINT` / `InvalidateRect`：未知系统窗口区域，保守整窗；
- `RequestFullRedraw()`：公共逃生舱，下一帧强制整窗；
- `RequestFullRedraw()` 在成功整窗提交前保持有效；
- 如果内部已有正在提交的帧，标记作用于下一次提交。

调度优先级固定为：

```text
外部整窗失效 / RequestFullRedraw / 未确认 Present / 恢复可见
> 本帧 damage 更新
> SkipUnchanged
```

任何整窗要求都不能被“无变化跳过”覆盖。

### 7.8.1 局部 Clear 语义

局部 `Clear(D)` 必须使用与 FullFrame 完全相同的 clear color 与 alpha：

- 透明内容表面仍清为透明；
- 不透明表面使用相同的主题/背景底色；
- Acrylic/Mica 内容表面不能局部清成黑色或错误主题色；
- 局部与整窗 Clear 的像素格式、alpha mode、颜色空间必须一致。

### 7.8.2 稳定 ID 与视觉 revision

- 元素 ID 使用单调递增、不可复用的 generation 标识；删除后旧 ID 永不分配给新元素；
- 跨帧 diff 以 `(id, generation, phase)` 为键；
- 内容、文本、图标、状态、provider、主题、字体、DPI、变换、裁剪、visibility、cache generation、绘制顺序等所有影响输出的输入必须进入相应 revision；
- 任一未知状态无法证明未变时，不得 SkipUnchanged，必须保守整窗或至少标脏。

### 7.9 Acrylic/Mica 边界

已经确认：

- `Present1` dirty rect 描述 `contentVisual_` 的内容交换链表面；
- Acrylic 是 root visual 的独立效果层；
- Mica 是独立 wallpaper visual；
- 内容表面局部更新不会直接重画 Acrylic/Mica；
- 但 DWM 最终按 HWND 视觉树合成，因此 Acrylic 背景自身变化、HostBackdrop 重新模糊、窗口尺寸/DPI/非客户区变化不由内容 dirty rect 控制。

策略：

- 普通 Acrylic 窗口的前景内容仍可使用 Direct partial 降低 ZufyUI 自己的 CPU/GPU 重画；
- DWM 的 Acrylic GPU 成本单独测量；
- `SetBackdrop`、参数变化、Mica 壁纸变化走 DComp 视觉更新与必要整窗；
- 不承诺内容 dirty rect 会线性减少 Acrylic blur 成本。

---

## 8. 方案对比与拒绝理由

| 方案 | 额外内存 | CPU | GPU | 结论 |
|---|---:|---|---|---|
| Direct partial + PaintPlan + PresentTransaction | 仅元数据，无全窗纹理 | 规划少量成本，跳过无关项后下降 | 应用光栅/写入下降；DWM 视是否利用 metadata | **最终核心** |
| Canonical 全窗表面 + 复制脏区 | 4K +31.64 MiB，另有对齐开销 | 增加复制调用 | 每脏像素多一次读+写 | 默认拒绝，只做直接路径失效时的后备 |
| 历史脏区交集复制 | 无全窗纹理 | 高 | 复杂但可减少 | 拒绝作为统一核心，依赖队列/丢帧、易错 |
| 通用静态/动态 DComp 多层 | 多交换链/表面可能显著增加 | 动态层减少 | 可能增加 DWM 混合 | 仅明确纯视觉动画层时条件使用 |
| D2D CommandList | 命令存储 | 可能下降 | 重放相同命令，光栅不必然减少 | profiling 后再做 |
| GPU cache atlas | 逻辑面积近似，页浪费不确定 | 创建次数下降，打包成本上升 | 局部性可能改善 | 有数据证明后再做 |
| 继续整窗全重画只加 Present1 metadata | 无 | 不变 | ZufyUI GPU 不下降，只可能影响 DWM/RDP | 不作为唯一目标 |

---

## 9. 更新后的预期性能数据

> 本节全部是**规划目标与预期区间，不是实测结果**。实现后必须按第 10 节测量；未达到则关闭默认档位或停止该方向。

### 9.1 内存预期

| 项目 | 当前 | 更新后预期 |
|---|---|---|
| 内容表面额外全窗纹理 | 0 | **0**（拒绝默认 canonical） |
| PaintPlan/Damage 元数据 | 无 | 每可见 op 约几十到百余字节量级；Demo 约 2,600 元素时预计亚 MB 级，具体以实测为准 |
| 离屏缓存预算 | 64 MiB 软预算 | 保持；不因新机制放开 Card 缓存或降低缓存管理 |
| Demo Working Set | 151–156 MB 均值 153.9 MB | 目标：无有意义增长，保持在测量噪声内；若明显高于 +2% 则视为回退 |
| 长页面滚过大量缓存控件后的缓存峰值 | 受 64 MiB 软预算约束 | 保持同样上限；不会因 canonical 再增加一整张窗口 |

内存目标不是“dirty rect 本身凭空省很多内存”，而是：

- cache budget/LRU 负责减少历史离屏缓存；
- direct partial 不再额外增加全窗纹理；
- 新机制总体保持显存中性、内存不回归。

### 9.2 CPU 与 Present 预期

| 场景 | 当前行为 | 预期目标 |
|---|---|---|
| 静止窗口的无效 timer tick | 可能仍整窗 Draw/Present | `SkipUnchanged`：无像素变化时不 Draw、不 Present；冗余 Present 预计下降 90–100% |
| 普通 60Hz 局部 hover / 小按钮 | 整窗遍历、整窗 Clear、整窗提交 | 小脏区场景 UI 侧绘制工作目标下降约 10–30%；damage 规划额外成本应远小于收益 |
| ProgressRing 等单一小动画 | 每帧整窗 FullFrame | Direct partial 后应用侧录制/光栅目标为脏区；具体 CPU 收益以实际测量为准 |
| 整窗 PageHost 转场、全屏动画 | 整窗 | Damage 接近全窗时回退 FullFrame；相对旧路径额外成本目标 < 几个百分点 |
| 多矩形分散变化 | 必须整窗 | 若矩形数量/面积超阈值整窗；只有小范围多矩形验证通过才启用，不以理论多矩形数字作为承诺 |
| 增量 PaintPlan 阶段 | 每帧全树解析/遍历 | 大型树小范围变化目标再降低 UI CPU 约 10–25%，未达收益则不启用该阶段 |

### 9.3 GPU 预期

| 指标 | 预期 |
|---|---|
| 应用进程 GPU 写入/光栅面积 | 脏区面积 1–5% 时，目标显存写入与绘制覆盖显著减少；应用 GPU 总量是否下降 10–30% 取决于固定遍历/命令开销，需实测 |
| DWM GPU（Backdrop None） | 有机会利用 dirty metadata 降低合成量，但不保证固定比例；目标不得恶化，最好观察到稳定下降 |
| DWM GPU（Mica） | Mica 静态壁纸层，背景无需重算；部分内容更新可能受益，仍需实测 |
| DWM GPU（Acrylic） | HostBackdrop + 模糊是表面外独立成本；内容 partial 不保证降低 40.5% 这类 DWM 主成本，必须单独测量并如实报告 |
| 显存 | 不增加 canonical 的 31.64 MiB；PaintPlan 元数据目标亚 MB 级 |
| 远程/间接显示 | 若系统利用 Present1 dirty metadata，有望减少传输；当前机器未做 RDP 基准，不写收益百分比 |

### 9.4 预期验收门槛

1. **正确性**
   - FullFrame 与 partial 逐帧像素对比一致；
   - 任意 z-order 覆盖、父 Overlay、透明、阴影、旋转/缩放、嵌套裁剪、缓存淘汰全部覆盖；
   - Present 状态机注入 busy/occluded/device lost/resize/丢帧后不丢 damage。
   - 阶段 2 必须额外验证 `BufferCount=2/3`、连续不同脏区、DWM 合成抓屏逐像素比对；若驱动/DWM 的未脏区域保留语义不满足，回退 canonical 或整窗。

2. **性能**
   - 目标小范围交互场景，应用 CPU 或 GPU 至少有一项稳定改善约 ≥10%；
   - DWM/系统 GPU 和帧延迟不得出现超过测量噪声的恶化；
   - damage 接近整窗时，partial 路径额外成本必须很低；
   - 如果测不到收益，默认保持 FullFrame，不把 dirty metadata 当作成功指标。

3. **内存**
   - Working Set/Private Bytes 不出现显著回退；
   - 离屏缓存保持在预算约束内；
   - 无 canonical 常驻全窗纹理。

4. **安全与职责边界**
   - 不修改 ZBroker/其他项目；
   - 不注入、不挂钩、不跨进程读取 DWM；
   - 不按控件类型/默认主题特判；
   - 不通过关闭 Acrylic/阴影/缓存来制造数字。

---

## 10. 分阶段路线图

### 阶段 0：核心定型，行为不变

- PaintPlan 元数据；
- DamagePlan 预测；
- PresentTransaction 状态机；
- RenderTargetLease；
- `ScheduleFrame` 与外部 `WM_PAINT` 分离；
- `RequestFullRedraw()`；
- 统计和调试可视化；
- 默认 FullFrame / TrackOnly。

成功标准：

- 整窗像素与现有版本一致；
- 所有脚本化场景预测范围覆盖真实变化；
- 无丢失 Present、无生命周期回退。

### 阶段 1：SkipUnchanged

- 仅当可以证明无输出变化时跳过 Clear/Draw/Present；
- 任何不确定都当有变化，保守整窗。

这是首个可以默认启用的性能档位。

### 阶段 2：Direct partial，opt-in

- 同步、不可丢帧、单 in-flight；
- 范围全部已知；
- 单脏矩形先启用，多矩形先测试后启用；
- `Backdrop::None`、Mica、Acrylic 分别测量；
- Present1 dirty rect 与修改区域完全一致。

### 阶段 3：增量 PaintPlan 与 subtree skip

- 样式/变换/布局无变化的子树复用解析记录；
- damage 之外的子树不执行绘制命令；
- 失效正确性必须保持不变。

### 阶段 4：条件性专项

- D2D CommandList：只有 D2D 录制成为热点时；
- GPU atlas：只有大量小缓存、分配碎片/创建成本成为热点时；
- DComp 纯视觉属性动画层：只有明确声明像素不变、只动 transform/opacity 时；
- canonical：只有 direct 写后缓冲在真实驱动上无法证明正确，并且 canonical 仍比整窗便宜时才作为内部后备。

---

## 11. 结论

1. `v2.3.7` / `v2.3.8` 已经改善数据视图稳定性、缓存生命周期和隐藏窗口帧时钟；这些是有测试支撑的真实更新。
2. `v2.3.8` 没有显著改善正常可见窗口的 DWM GPU，这是机制边界决定的结果，不应包装成 DWM 优化。
3. 下一阶段不应增加 canonical 全窗表面作为默认核心，因为它在 4K 上直接增加约 31.64 MiB，并让每个脏像素多一次复制读写。
4. 最终核心是一次性定型的：

```text
PaintPlan + 保守 DamagePlan + Direct partial + PresentTransaction
```

5. 最先收益最大且风险最低的是 `SkipUnchanged`；其次是范围可证明时的 Direct partial；增量 PaintPlan 进一步降低 CPU；atlas/CommandList/通用 DComp 多层不作为核心前置。
6. 所有“预期性能数据”都必须经过真实基准和逐像素回归验证；如果没有净收益或正确性无法证明，应保持整窗路径，而不是继续堆叠复杂性。

## 12. 参考资料

- [ZufyUI 版本敏感性能数据](RELEASE_METRICS.md)
- [ZufyUI API 参考](src/API.md)
- [IDXGISwapChain1::Present1](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgiswapchain1-present1)
- [DXGI_PRESENT_PARAMETERS](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/ns-dxgi1_2-dxgi_present_parameters)
- [Flip model, dirty rectangles, scrolled areas](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/dxgi-1-2-presentation-improvements)
- [IDCompositionSurface::BeginDraw](https://learn.microsoft.com/en-us/windows/win32/api/dcomp/nf-dcomp-idcompositionsurface-begindraw)
- [DirectComposition](https://learn.microsoft.com/en-us/windows/win32/directcomp/directcomposition-portal)
- [ID2D1CommandList](https://learn.microsoft.com/en-us/windows/win32/api/d2d1_1/nn-d2d1_1-id2d1commandlist)
- 独立审核材料（工作区临时输入，不随正式发布包分发；结论已纳入本报告）：
  - `temp/dsh-audit-v2.3.7.md`
  - `temp/dsh-dirty-plan-review.md`
