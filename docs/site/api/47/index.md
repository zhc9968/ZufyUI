Window 为逐元素离屏位图维护软预算与离屏回收。当前帧可见缓存永不淘汰；Card 默认缓存关闭、阴影质量与所有 Provider 的绘制语义保持不变。

```cpp
struct RenderCachePolicy {
    bool enabled = true;
    uint64_t byteBudget = 64ull * 1024ull * 1024ull;
    uint32_t offscreenGraceMs = 1200;
};
struct RenderCacheStats {
    uint64_t bytes = 0;
    uint64_t visibleBytes = 0;
    uint64_t offscreenBytes = 0;
    uint64_t peakBytes = 0;
    uint64_t evictedBytes = 0;
    size_t entries = 0;
    size_t visibleEntries = 0;
    size_t offscreenEntries = 0;
    size_t evictions = 0;
    size_t bypasses = 0;
};
static void SetDefaultRenderCachePolicy(const RenderCachePolicy& policy);
static RenderCachePolicy GetDefaultRenderCachePolicy();
void SetRenderCachePolicy(const RenderCachePolicy& policy);
void ResetRenderCachePolicy();
bool IsRenderCachePolicyOverridden() const;
RenderCachePolicy GetRenderCachePolicy() const;
RenderCacheStats GetRenderCacheStats() const;
uint64_t TrimRenderCache();
```

###block_green_start
**推荐**

- 应用级用静态 `SetDefaultRenderCachePolicy` 设一次默认值，所有未覆盖的窗口继承它；需要单独调优的窗口调用 `SetRenderCachePolicy`，`ResetRenderCachePolicy` 清除窗口覆盖并重新继承应用默认值。
- 需要限制长页面 GPU/Private 峰值时设置 `byteBudget`；预算不足时只淘汰离屏且最久未使用的缓存，可见工作集超过预算时允许暂时超限，避免每帧重建。
- `offscreenGraceMs` 控制离屏对象保留多久后可回收；`TrimRenderCache()` 可立即强制回收全部离屏缓存并返回释放字节数。统计中的字节数是实际位图像素 `width × height × 4`，包含 bleed/shadow 扩展。
###block_green_end

###block_orange_start
**警告**

- 这是软预算与缓存生命周期管理，不改变 `SetUseCache(false)`、Card 默认不缓存或阴影质量；不要把它理解成“可见内容降质”。
- 应用级默认值作用于没有窗口覆盖的窗口；窗口覆盖存在时应用默认变化不会覆盖它。`IsRenderCachePolicyOverridden()` 可查询当前窗口是否显式覆盖。
- 被淘汰的元素滚回视口时会在同一帧重建缓存；`peakBytes`、`evictedBytes`、`evictions` 只增不减，重新创建 Window 才会清零。
- 隐藏、最小化或 DWM cloaked（如虚拟桌面切换）的窗口暂停帧时钟与动画推进，重新可见后恢复；不要用“失去前台焦点”代替可见性判断。
###block_orange_end

- **`版本`**：`v2.3.8` 新增窗口级缓存策略、统计、强制裁剪与 DWM cloak 感知。