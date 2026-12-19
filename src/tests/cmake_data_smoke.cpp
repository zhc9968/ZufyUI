#include "ZufyUI/data/ListView.h"

int main() {
    ZufyUI::ListView view;
    view.AddItem(L"CMake target");
    return view.GetItemHeight() >= 1.0f && view.GetItemCount() == 1 ? 0 : 1;
}
