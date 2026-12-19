# ZufyUI 文档

- 在线阅读（推荐）：[中文文档](https://zhc9968.github.io/ZufyUI/docs/) · [English documentation](https://zhc9968.github.io/ZufyUI/docs/en/)
- 直接进入 API：[中文 API](https://zhc9968.github.io/ZufyUI/docs/api/) · [English API](https://zhc9968.github.io/ZufyUI/docs/en/api/)
- 文档源文件在 [`src/`](src/)：[`src/API.md`](src/API.md) / [`src/API.en.md`](src/API.en.md)
- 工程与目录说明：[`ENGINEERING.md`](ENGINEERING.md) / [`ENGINEERING.en.md`](ENGINEERING.en.md)
- 其它：[易错点总表](pitfalls.md)

> 本目录统一保存站点源文件与生成结果：`python tools/build_docs.py` 读取 [`site.json`](site.json)，通过通用 `md2html` 从 `src/` 生成到 [`site/`](site/)，正式静态站点随仓库提交并由 gh-pages 同步发布。旧的 `API.html` / `API.en.html` 地址保留为兼容重定向。
