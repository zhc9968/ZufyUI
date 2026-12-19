- 控件一律 `std::shared_ptr<T>` 拥有，用 `std::make_shared<T>()` 创建。
- 通过布局/容器的 `AddChild()` 挂到父容器；父容器保存子元素的 `shared_ptr`，**父容器存活期间子元素不会释放**。
- 脱离布局后若没有其它 `shared_ptr`，元素即回收；元素析构会自动释放自身离屏缓存与已注册连接（内部 `ConnectionGroup`）。
- 一个元素同时最多只能有一个父级。容器会忽略空指针、已挂到其它父级/窗口的元素，以及会形成父子环的挂载；需要迁移时先显式移除旧父级。
- 单内容替换接口先验证新子树是否可被接管，再替换旧子树；接管失败时旧内容保持不变。移除、清空和容器析构都会撤销直接子元素的父级关系，脱离后的子树可再次挂载。

###block_green_start
**推荐的所有权模型**

控件由 `std::shared_ptr` 拥有；父容器通过 `AddChild` 持有子元素。跨层引用用裸指针或 `weak_ptr`，不要反向持有父容器的 `shared_ptr`，也不要让两个容器同时拥有同一个控件。
###block_green_end

###block_red_start
**易错**

- `UIElement::SetParent` 存的是**裸指针**（非拥有）；所有权永远在容器/`Application` 的 `shared_ptr` 上。窗口在元素里只以 **window id** 记录，避免窗口先销毁导致 UAF。
###block_red_end