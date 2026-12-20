```cpp
template<typename... TArgs> class ZSignal {
    using SlotType = std::function<void(TArgs...)>;
    Connection connect(SlotType slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread,
                       std::shared_ptr<ConnectionGroup> group = nullptr);
    template<class Receiver, class Slot>
    Connection connect(Receiver* receiver, Slot&& slot,
                       ConnectionThread thread = ConnectionThread::CurrentThread);
    void Fire(TArgs... targs) const;    // 触发
    void operator()(TArgs... targs) const;
};
```
- 触发用 `Fire`（**没有 `emit` 宏**）。
- `ZSignal` **不可拷贝、不可移动**；信号是控件/窗口的成员，不要放进可移动容器。
- 信号参数按**左值**传给槽；槽不要写 `T&&` 形参，大对象建议 `const T&`。

###block_red_start
**易错**

- `Fire` 基于**快照**遍历，槽内可以安全 `disconnect`；槽内再次 `Fire` 同一信号会走“重入”分支（局部拷贝），**不要**在重入里做递归深链。
- `Fire` 与 `ZSignal` 析构并发是 UB；信号必须在同一线程完成触发/析构。
- `CurrentThread` 槽仍在调用方线程同步执行，抛异常会直接穿出 `Fire`，后续槽不再执行；不要依赖它在 UI 事件循环外终止进程。
- `NewThread` / `UIThread` 属于跨线程边界：C++ 异常被捕获并调用 `RecordError()`（调试通道 cmd 13 可查），不会终止进程；这不等价于捕获 access violation 等结构化异常。
###block_red_end

- **`版本`**：`v1.18.0` 加 RAII 守卫：槽抛异常也会正确还原重入深度并释放快照；`v1.24.0` 禁止移动。