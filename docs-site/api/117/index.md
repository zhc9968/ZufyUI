###block_green_start
**推荐**

- 把 VectorGeometry 当作可缩放矢量图片资源：解析 SVG path data、归一化坐标，再查询几何/长度。
###block_green_end

###block_orange_start
**警告**

- 它不承载界面结构或控件逻辑；不要把路径数据当成声明式 UI 描述。
###block_orange_end

- `ZufyUIVector.h` 提供 SVG path data 解析、归一化路径、几何组合和长度查询，是图片资源而非 UI 树。