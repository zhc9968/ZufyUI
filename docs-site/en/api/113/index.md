###block_green_start
**Recommended**

- Reuse TextEdit/CodeEditor for multiline editing and code display; hand wheel scrolling to an outer ScrollViewer at the boundary.
###block_green_end

###block_orange_start
**Warning**

- Current line and selection must stay visibly distinct, syntax colours must follow theme changes, and code must not be painted one flat blue.
###block_orange_end

- TextEdit hands the wheel to an outer viewer at its scroll boundary; CodeEditor separates keywords, strings, numbers, comments, current line and selection.