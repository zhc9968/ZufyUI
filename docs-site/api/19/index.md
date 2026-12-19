```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- `UIElement` / `Window` 内部用它批量断开自己注册的所有连接。
- `size()` 只统计仍存活的连接；已手动断开的连接不计数。

###block_red_start
**易错**

- `ConnectionGroup` 的 `disconnectAll()` 只移除连接，不执行用户槽。
###block_red_end