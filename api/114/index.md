###block_green_start
**推荐**

- 按控件名选用对应类并只设置业务需要的属性；所有控件都保持纯指令式 setter/信号。
###block_green_end

###block_orange_start
**警告**

- 网格和通道行服从有限父宽；放进表单前先约束父容器，不能靠横向溢出展示全部项。
###block_orange_end

- 日期时间、颜色、快捷键、搜索、标签、分页、评分、骨架、步骤、导航与表单辅助控件均使用显式属性 setter 和状态信号；不引入绑定表达式。
- `SearchBox::SetPlaceholder` / `GetPlaceholder` 转发内部编辑框；复合控件按分配宽度压缩输入区，提交与清除按钮仍保持在自身 bounds 内。