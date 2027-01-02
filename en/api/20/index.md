```cpp
class ConnectionGroup : public std::enable_shared_from_this<ConnectionGroup> {
    void disconnectAll(); size_t size() const;
};
```
- Used internally by `UIElement` / `Window` to disconnect all connections they own.
- `size()` counts only live connections; manually disconnected connections are not counted.

###block_red_start
**Pitfall**

- `disconnectAll()` only removes connections; it does not invoke user slots.
###block_red_end