#include "ZufyUIWindowTool.h"
#include "ZufyUI.h"
#include "ZufyUIWidgets.h"
#include "ZDataViewer.h"
#include "ZufyUIProfessional.h"
#include "ZufyUIDsl.h"

int main() {
    ZufyUI::Color color = ZufyUI::Color::FromArgb(255, 32, 64, 96);
    auto button = ZufyUI::dsl::ZBtn(L"CMake");
    return (color.a > 0.0f && button.ptr() != nullptr) ? 0 : 1;
}
