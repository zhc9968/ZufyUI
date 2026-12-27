###block_green_start
**Recommended**

- Combine series, markers, area fill and axes through explicit chart APIs; separate data updates from style updates.
###block_green_end

###block_orange_start
**Warning**

- Colours, markers and area alpha are explicit visual state; theme changes must not leave stale paint values inside Draw.
###block_orange_end

```cpp
enum class Marker { None, Circle, Square };
void SetLineWidth(float);  void SetSmooth(bool);  void SetDashed(bool);
void SetShowMarkers(bool);  void SetMarkerSize(float);  void SetMarker(Marker);
void SetAreaFill(bool on, float alpha=0.25f);
```