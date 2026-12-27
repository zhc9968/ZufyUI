```cpp
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZufyUIDsl.h"

using namespace ZufyUI;
using namespace ZufyUI::dsl;

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    auto nameBox = ZTxt().placeholder(L"在这里输入...");
    auto greeting = ZLbl(L"你好，等待输入...");
    auto greetBtn = ZBtn(L"打招呼");

    auto root = ZCol(
        ZRow(ZLbl(L"你的名字："), nameBox).spacing(12),
        greeting.vWeight(1),
        ZRow(greetBtn).spacing(12)
    ).spacing(10).margin(Thickness(20));

    greetBtn.on<&Button::Clicked>([nameBox, greeting] {
        auto name = nameBox->GetText();
        greeting->SetText(name.empty() ? L"你好，陌生人。" : L"你好，" + name + L"！");
    });

    return ZApp().title(L"ZufyUI DSL 示例").size(760, 520).root(root).run();
}
```

- `ZTxt()` / `ZLbl()` / `ZBtn()` 返回**已经创建好的控件句柄**；`nameBox` 不是空壳。
- 不需要先写 `Ref<TextBox>()` 再“等它变成控件”。
- `ZApp().run()` 内部已经 `Create → 应用配置 → Show → Run`，不要额外 `win->Show()`。
- 如果项目启用了预编译头，文件第一行需要 `#include "pch.h"`；这是工程配置，不属于 ZufyUI API。

###block_green_start
**推荐写法**

能内联就内联：`ZRow(ZLbl(L"名字"), ZTxt().placeholder(L"..."))`。只有后面还要读取/修改某个控件时，才用 `auto nameBox = ZTxt()` 保存句柄；不要用空 `Ref<T>()` 占位。
###block_green_end