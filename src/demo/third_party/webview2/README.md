# WebView2 SDK (Demo-only)

This directory contains the official Microsoft WebView2 SDK pieces needed by the
ZufyUI demo:

- NuGet package: `Microsoft.Web.WebView2` `1.0.3967.48`
- Source: <https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.3967.48>
- Runtime: the installed Microsoft Edge WebView2 Evergreen Runtime

Bundled files:

- `include/WebView2.h`
- `bin/amd64/WebView2Loader.dll`
- `bin/x86/WebView2Loader.dll`
- `LICENSE.txt`, `NOTICE.txt`

`WebView2Demo.cpp` loads `WebView2Loader.dll` dynamically from the directory
that contains `ZufyUI.exe`. The main ZufyUI library never includes `WebView2.h`
and does not link the loader.
