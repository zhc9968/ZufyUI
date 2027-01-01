Before every presentation Window walks the complete PaintPlan and compares stable element IDs, revisions, cumulative matrices, clips and paint order with the previous frame. Changes in content, size, transforms, insertion/removal or overlap order produce old-union-new damage rectangles. Partial mode clears and replays only the clipped dirty rectangle, then submits it through `Present1`; frames with no visible change can skip Present.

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
    uint64_t fallbackNoDamage = 0;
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

#ifdef ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY
void SetPresentDamageDebugOverlay(bool enabled);
bool GetPresentDamageDebugOverlay() const;
void SetPresentDamageDebugOverlayColor(Color color);
Color GetPresentDamageDebugOverlayColor() const;
#endif
```

###block_green_start
**Recommended**

- Start with `FullFrame`; after verifying there are no global overlays, tooltips or non-blocking Present dependencies, set the window to `PartialWhenSafe`. Configure the application default with static `SetDefaultPresentDamagePolicy`; a window can override it through `SetPresentDamagePolicy` and return to inheritance with `ResetPresentDamagePolicy`.
- Acrylic blur is an independent surface; foreground content may use partial presentation only when the window explicitly sets `allowAcrylicContentPartial = true`. Call `RequestFullRedraw()` whenever a full-window frame must be forced.
- Inspect `GetPresentDamageStats()` for `framesPartialAccepted`, `framesSkippedNoDamage`, `pixelsComposed` and each `fallback*` reason. In the Demo, “Window properties → Rendering and transitions” switches policies and the experimental purple overlay; purple marks only pixels actually updated by the current frame.
###block_green_end

###block_orange_start
**Warning**

- The current implementation submits at most one merged physical dirty rectangle. `maxDirtyRects` and `fullRepaintAreaRatio` are reserved for a later multi-rectangle planner; do not assume multiple rectangles are submitted today.
- First paint, theme reapplication, an explicit full-redraw request, Present retries/device recovery, non-blocking Present, window move/size, global `DrawOverlay`, active tooltips and debug highlighting still submit a full frame. These are correctness boundaries; do not hide the purple overlay or shrink clipping to bypass them.
- `SkipUnchanged` is available only with `Backdrop::None`; `PartialWhenSafe` on Acrylic requires explicit opt-in. Turning the experimental overlay off triggers one full redraw to erase purple pixels already written into the swap chain.
###block_orange_end

- **`Version`**: `v2.4.1` adds PaintPlan/DamagePlan partial Present, unchanged-frame skipping, policy/statistics APIs, forced full redraw and the experimental dirty-region overlay.