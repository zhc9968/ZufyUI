# 第三方代码声明 / Third-Party Notices

## Microsoft WebView2 SDK

Demo 的 WebView2 示例在 `src/demo/third_party/webview2/` 内附带 Microsoft WebView2 SDK
（NuGet 包 `Microsoft.Web.WebView2` 版本 `1.0.3967.48`）的官方 `WebView2.h`、
x64/x86 `WebView2Loader.dll` 以及原始 `LICENSE.txt` / `NOTICE.txt`。

- Source: https://aka.ms/webview
- Package: https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.3967.48
- Copyright: Microsoft Corporation
- License: 见 `src/demo/third_party/webview2/LICENSE.txt` 与 `NOTICE.txt`

这些文件只由 Demo 的可执行程序动态加载，用于验证 `HwndView`/`WebView` 托管真实
WebView2 HWND；主库头文件、公共 API 与静态/动态库本身不依赖 WebView2。

## whrct22（gitee）/ ZufyUI 社区分支

### v2.6.0 · 声明式伴随层与工具

感谢 **whrct22（gitee）** 维护并分享 [ZufyUI 社区分支](https://gitee.com/whrct22/ZufyUI)。本次对照提交为 `21dfaf833366f95c8a86f5a3da127eeb2be49b2e`，MIT 许可证，沿用 `Copyright (c) 2026 zhc9968`，许可全文见 [LICENSE](LICENSE)。

官方版移植并手工适配了 `zufyui.ui.v1` 文档与模块、响应式布局、ViewModel 绑定、命令和热重载，参考社区设计器预览与编辑流程、检查工具及 MCP 工作流。SettingsStore 参考可注入后端、备份回退、迁移和布局快照的设计。适配范围限于可选伴随层与工具，未整包引入社区工程。控件实例、布局挂载、绘制及事件使用官方 C++ API。

### v2.2.0 模块化工程方向

v2.2.0 将单体公共头按 `core / style / platform / drawing / controls / data / charts / services / professional / dsl` 六层拆分，并评估可选 C++20 named modules 的工程方向，参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支的模块化整理思路：

- Source: https://gitee.com/whrct22/ZufyUI
- Author: whrct22（gitee）
- License: MIT

v2.2.0 模块化整理时，官方版未复制社区源码，未引入其声明式 UI、StyleManager、ViewModel 或响应式路线；拆分、依赖归位、CMake 目标、多 TU 与 named modules 均基于官方聚合头源码重新审核实现。**感谢 whrct22（gitee）提供模块化工程思路与持续贡献。**

### v2.1.1 拖放所有权边界修复

v2.1.1 的 `IDataObject::SetData` 边界处理参考自 **whrct22（gitee）** 维护的 ZufyUI 社区分支 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`：

- Source: https://gitee.com/whrct22/ZufyUI
- Author: whrct22（gitee）
- License: MIT

该修复确保在 `fRelease=TRUE` 且格式不支持、`tymed` 不匹配、句柄/缓冲区无效或锁定失败等错误路径仍通过 RAII 释放 `STGMEDIUM`。官方版手工整理为函数作用域 RAII 并新增边界回归断言，没有整包导入社区代码。**感谢 whrct22（gitee）的及时修复与贡献。**

### v2.1.0 命令式能力同步

本项目 v2.1.0 的八层指令式能力规划，以及 Flyout/RichToolTip、HitShape/InputLayers、DataGrid/ViewDataSource、表单/通用/专业控件、DrawSurface/VectorGeometry、SystemTray、PathPicker/FileDropZone 等功能的 API 形状、交互与实现思路，参考并手工适配自 **whrct22（gitee）** 维护的 ZufyUI 社区分支：

- Source: https://gitee.com/whrct22/ZufyUI
- Author: whrct22（gitee）
- License: MIT

v2.1.0 当时，社区版中的声明式 UI、绑定、ViewModel、设计器、响应式布局和 Windows 旧版渲染回退没有合入官方主线；本项目也没有整包照搬社区代码，所有吸收内容均按官方指令式结构和主题 Provider 架构重新审核、拆分与实现。**感谢 whrct22（gitee）持续维护社区分支并向本项目提供思路与贡献。**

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

上述代码均为手工适配而非整包合入。v2.2.0 仅参考模块化工程方向；v1.27.3 的弹窗行为对应所列历史 commit；v2.1.1 的 `SetData` 边界修复对应社区 commit `dbd351c35d84a58dc1c258f6e98131c95d9818cd`；v2.1.0 的社区能力同步请以 <https://gitee.com/whrct22/ZufyUI> 社区仓库及其审查时的主线为准。若需追溯完整来源，请查看上述仓库与历史提交。
