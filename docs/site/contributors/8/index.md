**社区提供的思路**：现代应用需要 InfoBar/Notification、日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、NavigationView、FormField 等常用件，而不是每个应用重复搭建。

**官方版落地范围**：信息提示、日期时间/日历/范围、颜色面板、快捷键、搜索/自动补全、标签/徽章、通知、分页、评分、骨架、步骤、导航、空状态、Toast/TeachingTip、FormField、SystemTray 等；同时保留官方控件命名、信号风格和主题 Provider。

**官方版改进**：Notification 关闭叉改为无常态背景、悬停向提示色加深、按下立即关闭；NavigationView 改用单列圆角按钮 TreeView；表单网格服从有限父宽，Date/Color/Tag/Search 不把页面横向撑爆。社区提供的是控件清单和场景，官方在此基础上重做了视觉细节与 Fluent 默认体验。