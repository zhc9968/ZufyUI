###block_green_start
**推荐**

- 只有确实需要任务栏身份/通知归属时才注册 AUMID，并显式提供身份信息。
###block_green_end

###block_orange_start
**警告**

- 应用注册涉及用户级注册表和图标缓存；必须尊重显式授权宏，退出时清理自己写入的内容。
###block_orange_end

```cpp
struct AppInfo { std::wstring displayName, aumid; std::shared_ptr<Image> icon; };
bool RegisterApp(const AppInfo&);     // 或 Application::Instance().RegisterApp(info)
```
- 默认只设 AUMID（零文件/注册表副作用）；定义 `ZUFYUI_ALLOW_APP_REGISTRATION` 才会写 `%LOCALAPPDATA%\ZufyUI\AppReg\...` 与 `HKCU\...\AppUserModelId`（让 Win10/11 toast 显示应用名/图标），退出自动清理。