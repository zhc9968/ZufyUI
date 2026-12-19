#include "ZufyUI/controls/BasicControls.h"

int multi_tu_widgets_value() {
    auto button = std::make_shared<ZufyUI::Button>(L"multi-tu");
    button->SetWidth(96.0f);
    button->Measure(ZufyUI::Size(320.0f, 200.0f));
    return button->GetDesiredSize().width > 0.0f ? 1 : 0;
}
