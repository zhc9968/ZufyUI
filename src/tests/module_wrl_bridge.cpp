#include <wrl/implements.h>

int zufyui_module_wrl_bridge() {
    return Microsoft::WRL::Details::ModuleBase::module_ != nullptr ? 1 : 0;
}
