官方版不是单向获取。吸收过程中也审计了社区实现，并把确认的问题记入 `docs/community-feedback.md`，便于后续向社区提交 issue。

**已确认的回馈项**：社区 `IDataObject::SetData` 在“不支持的格式”或 `tymed` 不匹配等错误分支未在 `fRelease=TRUE` 时释放 `STGMEDIUM`，违反 Windows COM 所有权契约并可能泄漏 HGLOBAL。官方移植版本统一走释放收尾，在支持格式、存储介质不匹配、句柄无效和锁失败路径都正确释放。

**官方版对吸收代码的进一步加固**：窗口消息栈保活修复嵌套模态循环 UAF；Window 析构/销毁回调前先退出登记表；Flyout 时钟提前连接，PathPicker Flyout 无淡入并直接驱动拖动；DatePicker 快照立即刷新；所有核心路径新增真实回归断言，而不是只验证“能编译”。