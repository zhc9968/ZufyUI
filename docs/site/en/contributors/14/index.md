These were not forgotten; they conflict with official constraints or carry too much maintenance cost:

- **Declarative JSON UI, watched hot reload and a designer**: the official library remains imperative C++; providers change visuals and never parse a UI tree.
- **ViewModel, Observable and binding expressions**: signals already cover the use cases; the MVVM abstraction tax is rejected.
- **The whole responsive-layout family**: explicitly deferred for this round so the mainline does not grow a second layout paradigm.
- **Windows 7/8/11 multi-backend fallback**: explicitly deferred; ordinary Direct2D, software DC and GDI/DIB routes are not mixed into the current modern composition mainline.
- **Community StyleManager / Design scopes**: the official edition keeps one three-layer StyleProvider rather than maintaining two style systems.
- **The full IDE/MCP/code-generation toolchain**: not merged as runtime library API.