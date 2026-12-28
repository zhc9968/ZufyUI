```cpp
const detail::FrameStats& DebugStats() const;
std::wstring detail::DumpFrameStats(Window*);

struct detail::FrameStats {
    unsigned long long frame;
    double deltaTimeMs, frameIntervalMs, advanceMs;
    double renderMs, cacheMs, composeMs, presentMs, frameMs;
    int elementCount, visibleCount, pendingRepaint, activeAnims;
};
```
- `deltaTimeMs` 是钳制后的动画步长；`frameIntervalMs` 是相邻 `AdvanceFrame` 的未钳制墙钟间隔。
- `advanceMs` 为布局/动画/收集，`cacheMs` 为缓存预通道，`composeMs` 为交换链目标 `BeginDraw → EndDraw`，`presentMs` 包含阻塞等待，`frameMs` 为整次 `RenderFrame` 墙钟。
- 兼容字段 `renderMs = cacheMs + composeMs`，不再包含 Present 等待；所有计数都是当前帧快照，`visibleCount` 不跨帧累计。
- `DumpFrameStats()` 输出 `interval / dt / advance / render / cache / compose / present / frameWall` 与元素计数。