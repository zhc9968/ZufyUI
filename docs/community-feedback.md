# whrct22/ZufyUI 上游问题记录

本文只记录审计社区版时确认的问题，供后续向社区仓库提交 issue；不代表当前主线存在同样问题。

## 2026-12-18 · `IDataObject::SetData` 在错误路径漏释放 `STGMEDIUM`

- 社区仓库：<https://gitee.com/whrct22/ZufyUI>
- 参考版本：`1b89843aaf0e6b93a02ce6cce8d9d704604bb516`；问题在 `7207f61` 中仍存在
- 文件：`ZufyUIDragDrop.h`，`detail::DataObjectImpl::SetData`
- 严重性：中低；错误格式或 tymed 被写入时可能泄漏 HGLOBAL 等 COM 存储介质

### 现象

`SetData` 接收 `fRelease` 参数，但在以下分支直接返回：

- 格式不是 `CFSTR_PERFORMEDDROPEFFECT`
- `fe->tymed` 或 `sm->tymed` 不是 `TYMED_HGLOBAL`

这些路径没有在 `fRelease == TRUE` 时调用 `ReleaseStgMedium`。Windows 的
`IDataObject::SetData` 契约规定，调用方传入 `fRelease=TRUE` 后，所有权交给被调用方，
被调用方必须负责释放 `STGMEDIUM`。

### 最小修正建议

在任何可能返回的路径统一释放介质，例如：

```cpp
auto finish = [&](HRESULT hr) {
    if (release) ReleaseStgMedium(sm);
    return hr;
};
```

然后让格式不支持、tymed 不匹配、句柄无效和读锁失败等路径都通过 `finish(...)` 返回。

### 依据

- Microsoft Learn：[IDataObject::SetData](https://learn.microsoft.com/windows/win32/api/objidl/nf-objidl-idataobject-setdata)
  - “If `TRUE`, the data object called ... owns the storage medium after the call returns ...
    must free the medium ... by calling `ReleaseStgMedium`.”

### 当前主线处理

当前 `ZufyUI` 的移植版本已经对所有错误分支统一执行释放，并保留 `fRelease == FALSE`
时由调用方持有介质的语义。
