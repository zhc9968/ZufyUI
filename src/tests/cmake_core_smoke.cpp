#include "ZufyUI/core/Application.h"

int main() {
    const auto& theme = ZufyUI::ThemeManager::AppTheme();
    ZufyUI::Color accent = theme.Get(ZufyUI::ThemeRole::Accent);
    return accent.a > 0.0f ? 0 : 1;
}
