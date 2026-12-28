###block_green_start
**推荐**

- 多行编辑与代码展示优先复用 TextEdit/CodeEditor；滚动边界交给外层 ScrollViewer。
###block_green_end

###block_orange_start
**警告**

- CodeEditor 当前行与选区要明显区分，代码语法色刷新时要跟随主题，不能把整块涂成同一种蓝色。
###block_orange_end

- `TextEdit` 到滚动边界后把滚轮交给外层；`CodeEditor` 区分关键字、字符串、数字、注释以及当前行与选区。