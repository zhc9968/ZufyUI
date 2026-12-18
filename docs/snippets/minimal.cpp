#include "ZufyUIWidgets.h"
using namespace ZufyUI;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    Window window;
    if (!window.Create(900, 600, L"Hello ZufyUI"))
        return 1;

    auto button = std::make_shared<Button>(L"Click me");
    button->Connect(button->Clicked, [] {
        MessageBoxW(nullptr, L"Hello ZufyUI!", L"ZufyUI", MB_OK);
    });
    window.GetRootColumnBox()->AddChild(button);

    window.Show();
    window.Run();
    return 0;
}
