- 每个控件有 `inline static` 的 `Default*` 静态字段（如 `Button::DefaultSize`）。
- `static SetDefault*()` 修改后**只影响之后新建的实例**；实例级 setter 只影响该实例。

###block_red_start
**易错**

- 静态默认字段是**进程全局**的；多窗口若需要不同观感，请在创建前设置或逐实例 setter。
###block_red_end