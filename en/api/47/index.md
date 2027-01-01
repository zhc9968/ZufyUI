Before every presentation Window walks the complete PaintPlan and compares stable element IDs, revisions, cumulative matrices, clips and paint order with the previous frame. Changes in content, size, transforms, insertion/removal or overlap order produce multiple old-union-new damage candidates, planned together with independent ranges from external requests, focus, Tooltips and Overlays. Partial mode normalizes at most `maxDirtyRects` pairwise-disjoint physical-pixel rectangles, restores the background for each, replays the scene once, and submits the complete list through one `Present1` call. Frames with no visible change can skip Present.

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
**Recommended**

- Start with `FullFrame`; after verifying range-aware global overlays, normal Tooltip geometry and no non-blocking Present dependency, set the window to `PartialWhenSafe`. Configure the application default with static `SetDefaultPresentDamagePolicy`; without a window override it directly drives the presentation path, while `SetPresentDamagePolicy` overrides it for one window and `ResetPresentDamagePolicy` restores inheritance.
- Acrylic blur is an independent surface; foreground content may use partial presentation only when the window explicitly sets `allowAcrylicContentPartial = true`. Call `RequestFullRedraw()` whenever a full-window frame must be forced.
- A normal element's `bleed + shadow extent` enters PaintPlan whether or not offscreen caching is enabled. If `RenderContent()` bypasses the base element tree, it is forced to full frames after the first frame and counted in `fallbackCustomRender`. If the override still calls the base but adds direct drawing, report the old-union-new client-area DIP region through `RequestPresentDamage(Rect)` for every visual change; use `RequestFullRedraw()` when the region is unbounded or completeness cannot be proved.
- Self-painted composite controls may call `RequestRepaint(Rect)` for local changes in `GetArrangedRect()` coordinates; the window maps ancestor transforms/clips and keeps distinct local ranges on the same element. Ordinary controls keep using the argument-less `RequestRepaint()`. A whole-element request already pending in that frame cannot be narrowed by a later local hint. Repeated `RequestPresentDamage(Rect)` calls likewise keep their independent ranges.
- Inspect `GetPresentDamageStats()` for `framesFull`, `framesPartialAccepted`, `framesSkippedNoDamage`, `dirtyRectsPredicted`, `dirtyRectsSubmitted`, `pixelsComposed`, `pixelsDeclaredDirty` and each `fallback*` reason. In the Demo, “Window properties → Rendering and transitions” switches policies and the experimental purple overlay; it marks each region actually updated by the frame.
###block_green_end

###block_orange_start
**Warning**

- `maxDirtyRects` values below 1 are treated as 1. Each candidate becomes physical pixels with a 1px guard for anti-aliased edges. Overlapping ranges are coalesced; when candidates still exceed the budget, pairs are combined by final added area including any further intersections absorbed by the expanded box. When the final rectangles' total area reaches `fullRepaintAreaRatio` of the client area, presentation falls back to a full frame. Values `<= 0` or non-finite disable the threshold, values greater than `1` are treated as `1`, and hits increment `fallbackAreaRatio`. A frame with more than 64 independent candidates uses one conservative bounding rectangle instead of large combinatorial searches on the UI thread, so it may trigger the area fallback more readily.
- `dirtyRectsPredicted` accumulates the final planned rectangle count and `dirtyRectsSubmitted` the count actually presented successfully. `pixelsDeclaredDirty` and `pixelsComposed` accumulate declared/composed areas after a successful commit. `framesFull` and `framesPartialAccepted` count successfully presented frames only.
- First paint or an unconfirmed baseline after swap-chain recreation, the single full-frame transaction of a theme switch, an explicit full-redraw request, Present retries/device recovery, non-blocking Present, window move/size, an unbounded `DrawOverlay` and debug highlighting still submit a full frame. Unsubscribing or bounding an unknown overlay first erases its unknown pixels with a full frame. After the theme transaction, later updates return to partial presentation. Range-aware `DrawOverlay` and active Tooltips use their declared and previous ranges for partial presentation. Failure of `EnsureSwapBackBuffer`, `EndDraw` or `Present1` keeps a sticky full-frame requirement until a successful commit; retries, occlusion and device recreation must not clear it.
- `RequestPresentDamage(Rect)` records client-area DIP bounds; it does not redraw the scene for you. Direct drawing must honor the active clip and repaint complete content within each range. It affects only subsequent visual changes and cannot retroactively clear pixels already in the swap chain, so report old union new before committing a change. Multiple local rectangles replay through one geometry mask, so `RenderContent()` and `DrawOverlay` are still each called once per frame. Custom painting that calls `Clear`, reads prior destination pixels, or uses destination-dependent blending on the partial path should request full frames instead.
- `SkipUnchanged` is available only with `Backdrop::None`; `PartialWhenSafe` on Acrylic requires explicit opt-in. Turning the experimental overlay off triggers one full redraw to erase purple pixels already written into the swap chain.
###block_orange_end

- **`Version`**: `v2.4.1` adds PaintPlan/DamagePlan partial Present, unchanged-frame skipping, policy/statistics APIs, forced full redraw and the experimental dirty-region overlay; `v2.4.2` makes application defaults and the area threshold effective, covers uncached shadow/custom-paint bounds, completes Present failure recovery and adds `RequestPresentDamage()`; `v2.5.0` adds range-aware Overlay, old-union-new Tooltip/Combo damage, `RequestRepaint(Rect)`, leaf-only terminal animation frames and single-transaction theme switching; `v2.5.1` activates four multi-rectangle slots by default, one masked replay, multi-RECT `Present1`, final planned-area fallback and success-only statistics, and tightens swap-chain baselines, cache failure and transparent passive hover.