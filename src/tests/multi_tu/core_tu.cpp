#include "ZufyUI/core/Application.h"

ZufyUI::Theme& multi_tu_core_theme() {
    return ZufyUI::ThemeManager::AppTheme();
}

int multi_tu_core_value() {
    return multi_tu_core_theme().Get(ZufyUI::ThemeRole::Accent).a > 0.0f ? 1 : 0;
}
