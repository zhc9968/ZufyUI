#include "ZufyUI/core/StyleBridge.h"

ZufyUI::Theme& multi_tu_core_theme();
int multi_tu_core_value();
int multi_tu_widgets_value();
int multi_tu_data_value();
int multi_tu_professional_value();

int main() {
    const bool sharedTheme = &multi_tu_core_theme() == &ZufyUI::ThemeManager::AppTheme();
    const int core = multi_tu_core_value();
    const int widgets = multi_tu_widgets_value();
    const int data = multi_tu_data_value();
    const int professional = multi_tu_professional_value();
    return (sharedTheme && core == 1 && widgets == 1 && data == 1 && professional == 1) ? 0 : 1;
}
