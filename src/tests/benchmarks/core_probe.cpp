#include "ZufyUI/core/Application.h"

int zufyui_benchmark_core_probe() {
    return static_cast<int>(sizeof(ZufyUI::Theme));
}
