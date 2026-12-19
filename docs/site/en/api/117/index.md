###block_green_start
**Recommended**

- Treat VectorGeometry as a scalable vector image resource: parse SVG path data, normalize coordinates, then query geometry/length.
###block_green_end

###block_orange_start
**Warning**

- It carries no UI structure or control logic; never treat path data as a declarative UI description.
###block_orange_end

- `ZufyUIVector.h` provides SVG path-data parsing, normalized paths, geometry combinations and length queries as vector image resources, never a UI tree.