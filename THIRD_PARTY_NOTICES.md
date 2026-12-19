# 第三方代码声明 / Third-Party Notices

## whrct22（gitee）/ ZufyUI 社区分支

### v2.1.0 最近一次社区能力同步

本项目 v2.1.0 的八层指令式能力规划，以及 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等功能的 API 形状、交互与实现思路，参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支：

- Source: https://gitee.com/whrct22/ZufyUI
- Author: whrct22（gitee）
- License: MIT

社区版中的声明式 UI、绑定、ViewModel、设计器、响应式布局和 Windows 旧版渲染回退没有合入官方主线；本项目也没有整包照搬社区代码，所有吸收内容均按官方指令式结构和主题 Provider 架构重新审核、拆分与实现。**感谢 whrct22（gitee）持续维护社区分支并向本项目提供思路与贡献。**

### 历史弹窗行为适配

本项目自 v1.27.3 起，`Window` 的弹窗行为（`Placement`、`MoveBounds`、`CloseReason`、owner 跟随/移动边界、关闭拦截、标题栏按钮联动、弹窗首帧预渲染）参考并适配自 **whrct22** 维护的 ZufyUI 分支：

- Source: https://gitee.com/whrct22/ZufyUI
- Commit: `33c9d7e8c1608f850b6bb31da1692084a71a5721` (v1.29.0)
- Author: whrct22（gitee）<3540746063@qq.com>
- License: MIT

The fork is based on this project and publishes the upstream MIT license
(`Copyright (c) 2026 zhc9968`). This repository preserves that MIT notice in
`LICENSE`. The adapted portions remain under the MIT License; this notice
records their source and author.

## 中文说明

上述代码均为手工适配而非整包合入。v1.27.3 的弹窗行为对应所列历史 commit；v2.1.0 的最近一次社区能力同步请以 <https://gitee.com/whrct22/ZufyUI> 社区仓库及其审查时的主线为准。若需追溯完整来源，请查看上述仓库与历史提交。
