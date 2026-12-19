###block_green_start
**Recommended**

- The default paints only an outer shadow; opt into outer+inner or full filled shadow explicitly.
###block_green_end

###block_orange_start
**Warning**

- Align shadows to the element's real arranged bounds; never silently lower shadow quality or layers for uncached Cards.
###block_orange_end

```cpp
void SetShadow(bool);  bool HasShadow() const;
enum class ShadowMode { Filled, Outer, OuterInner };
void SetShadowMode(ShadowMode);   ShadowMode GetShadowMode() const;
void SetShadowColor(Color); SetShadowBlur(float); SetShadowOffset(float,float); SetShadowCornerRadius(float);
float GetShadowExtent() const;
```
- Uncached elements draw shadows directly in the normal composition pass; explicitly cached elements bake the shadow into their bitmap. `Card` is uncached by default.
- `Filled` keeps the legacy cumulative fill; `Outer` cuts out the object silhouette and keeps only the outer halo; `OuterInner` adds an inward-fading edge shadow. All elements default to `Outer`; other modes are opt-in.
- `Card` draws its own shadow from the resolved Provider corner radius and inset visible background bounds; the Window no longer draws Card shadows, preventing misalignment.