###block_green_start
**Recommended**

- Call the real Windows Shell file/colour dialogs and leave owner, filters, folder and multi-select policy to the caller.
###block_green_end

###block_orange_start
**Warning**

- Cancellation returns an empty optional, not an error; distinguish cancel, no selection and validation failure.
###block_orange_end

```cpp
struct FileFilter { std::wstring label; std::vector<std::wstring> patterns; };
struct FileDialogOptions {
    std::wstring title, initialDir, defaultFileName, defaultExtension;
    std::vector<FileFilter> filters; int filterIndex = 1;
    bool addAllFiles = true, pickFolders = false, multiSelect = false, save = false, forceFilesystem = true;
};
```
- Based on `IFileDialog`/`ChooseColor`; `forceFilesystem=true` forces a filesystem path.