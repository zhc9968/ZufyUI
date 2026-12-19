###block_green_start
**推荐**

- 调用 `ShowMessage` 后才显示内容；需要关闭能力就保留 closable，不需要可关掉。
###block_green_end

###block_orange_start
**警告**

- 关闭按钮是即时按下关闭，不再展示单独按下态；悬停只做无背景到提示色加深。
###block_orange_end

- 默认隐藏，调用 `ShowMessage` 后显示内容和可选关闭叉；关闭按钮由控件统一绘制，不再额外叠第二套外部按钮。