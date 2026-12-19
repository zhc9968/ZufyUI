- `auto nameBox = ZTxt();` returns `Ref<TextBox>` holding a real `std::shared_ptr<TextBox>`; `auto` hides the type, and normal use never needs to spell `Ref`.
- `Ref<T>()` is an **empty handle**, not a factory: it creates no control, `ZRow` / `ZCol` ignore it, and dereferencing it gives a null pointer. Normal UI code does not need it.
- Only use a default-constructed `Ref` for a class member assigned later or for an explicitly nullable reference; even then `std::shared_ptr<T>` with a member initializer is usually clearer.
- If you do not want the `Ref` fluent sugar, DSL containers also accept `shared_ptr`; use the core `Connect` for events:

```cpp
auto nameBox = std::make_shared<TextBox>();
nameBox->SetPlaceholder(L"Type here...");

auto root = ZCol(
    ZRow(ZLbl(L"Your name:"), nameBox).spacing(12)
);

nameBox->Connect(nameBox->TextChanged, [](const std::wstring&) {});
```

- Class-member example (do not treat an empty Ref as ordinary construction):

```cpp
dsl::Ref<Label> status_;          // empty handle; wait for assignment
status_ = dsl::ZLbl(L"Ready");    // now points at a real control
```