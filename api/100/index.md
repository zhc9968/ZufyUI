###block_green_start
**推荐**

- 始终调用真实 Windows Shell 文件/颜色对话框，并把 owner、过滤器、文件夹、多选策略交给调用方。
###block_green_end

###block_orange_start
**警告**

- 取消返回空 optional，不代表错误；调用方要区分取消、无选择和路径校验失败。
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- 基于 `IFileDialog`/`ChooseColor`；`forceFilesystem=true` 强制文件系统路径（否则可能返回虚拟项）。