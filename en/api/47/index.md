Window keeps a soft budget and offscreen reclamation policy for per-element bitmap caches. Caches used by the current visible frame are never evicted; Card's default cache-off policy, shadow quality and every Provider's paint semantics stay unchanged.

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
**Recommended**

- Configure the application default once with static `SetDefaultRenderCachePolicy`; every window without an override inherits it. A window needing its own tuning calls `SetRenderCachePolicy`; `ResetRenderCachePolicy` clears the override and resumes inheriting the application default.
- Set `byteBudget` when limiting GPU/Private peaks on long pages; under pressure only the oldest offscreen entries are evicted, and a visible working set above budget may temporarily exceed it instead of rebuilding every frame.
- `offscreenGraceMs` controls how long an offscreen cache may remain before reclamation; `TrimRenderCache()` immediately force-evicts all offscreen caches and returns released bytes. Stats count actual bitmap pixels `width × height × 4`, including bleed/shadow expansion.
###block_green_end

###block_orange_start
**Warning**

- This is a soft budget and cache-lifetime mechanism. It does not change `SetUseCache(false)`, Card's default cache-off choice or shadow quality; do not interpret it as visible-content degradation.
- The application default applies only to windows without an override; changing it never replaces an explicit window override. `IsRenderCachePolicyOverridden()` reports whether the current window has one.
- An evicted element rebuilds its cache in the same frame when it scrolls back into view. `peakBytes`, `evictedBytes` and `evictions` are monotonic until the Window is recreated.
- Hidden, minimized or DWM-cloaked windows (for example another virtual desktop) pause the frame clock and animation advancement, then resume when visible again; do not replace visibility with foreground-focus checks.
###block_orange_end

- **`Version`**: `v2.3.8` adds window-level cache policy, statistics, forced trimming and DWM cloak awareness.