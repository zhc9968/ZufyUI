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
- `deltaTimeMs` is the clamped animation step; `frameIntervalMs` is the unclamped wall-clock interval between `AdvanceFrame` calls.
- `advanceMs` covers layout/animation/collection, `cacheMs` the cache pre-pass, `composeMs` the swap-chain target `BeginDraw → EndDraw`, `presentMs` includes blocking waits, and `frameMs` is the full `RenderFrame` wall time.
- Compatibility field `renderMs = cacheMs + composeMs` and no longer includes Present wait. All counts are current-frame snapshots; `visibleCount` is never accumulated across frames.
- `DumpFrameStats()` prints `interval / dt / advance / render / cache / compose / present / frameWall` plus element counts.