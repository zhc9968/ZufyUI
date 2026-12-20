###block_green_start
**Recommended**

- Register an AUMID only when taskbar identity or notification grouping requires it, with explicit app identity.
###block_green_end

###block_orange_start
**Warning**

- Registration writes per-user registry/icon cache; require the explicit authorization macro and clean up what you created.
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);    // or Application::Instance().RegisterApp(info)
```
- By default only sets the AUMID (zero file/registry side effects); defining `ZUFYUI_ALLOW_APP_REGISTRATION` writes `%LOCALAPPDATA%\ZufyUI\AppReg\...` and `HKCU\...\AppUserModelId` (so Win10/11 toasts show the app name/icon); auto-cleans on exit.