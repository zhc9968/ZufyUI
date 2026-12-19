**原作者提供的思路**：不要只按“再加几个控件”思考，而要把现代桌面 UI 拆成资源/绘制、输入命中、弹层、数据、表单、专业控件、绘制表面与矢量资源等层，并明确每层提供什么。

**官方版怎样采用**：官方保留纯 C++ 指令式风格，把社区八层计划改成官方合并清单：三阶段 `PaintOverride` 与画笔/位图、Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、通用/表单控件、专业控件、DrawSurface、VectorGeometry/SystemTray。

**关键取舍**：社区计划里的规划方法被吸收，但社区整个代码架构没有整包搬入。每一项都要重新回答：是否符合官方指令式 API、是否复用现有 `StyleProvider`、是否保持默认 Fluent 外观、是否引入隐式绑定或声明式语义。