#include "ZufyUI/professional/Professional.h"

int multi_tu_professional_value() {
    ZufyUI::Command command(L"professional", []() {});
    return command.Run() && command.Text() == L"professional" ? 1 : 0;
}
