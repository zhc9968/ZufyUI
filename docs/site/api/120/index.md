- `auto nameBox = ZTxt();` 返回 `Ref<TextBox>`，内部持有真实的 `std::shared_ptr<TextBox>`；`auto` 把类型藏起来，正常使用不需要写出 `Ref`。
- `Ref<T>()` 是**空句柄**，不是工厂：它不会创建控件，`ZRow` / `ZCol` 会忽略它，直接 `->` 访问会得到空指针。普通界面不需要用它。
- 只有“类成员先声明、之后再赋值”或“明确需要可空引用”才用默认空 `Ref`；即使是这种场景，也建议优先用 `std::shared_ptr<T>` + 成员初始化。
- 不想用 `Ref` 的链式糖时，DSL 容器也直接接受 `shared_ptr`，事件改回核心 `Connect` 即可：

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"在这里输入...");

auto root = ZCol(
    ZRow(ZLbl(L"你的名字："), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- 类成员示例（不推荐把空 Ref 当普通构造）：

```cpp
dsl::Ref<Label> status_;          // 空句柄，等待赋值
status_ = dsl::ZLbl(L"就绪");     // 赋值后才指向真实控件
```