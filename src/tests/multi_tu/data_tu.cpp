#include "ZufyUI/data/ListView.h"

int multi_tu_data_value() {
    ZufyUI::ListView view;
    view.AddItem(L"row");
    return view.GetItemHeight() >= 1.0f ? 1 : 0;
}
