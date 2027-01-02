#include "ZufyUISettings.h"
#include "ZufyUIDeclarative.h"

int main() {
    ZufyUI::MemorySettingsBackend backend;
    ZufyUI::SettingsStore settings(backend);
    ZufyUI::Window window;
    ZufyUI::decl::Runtime runtime(window);
    runtime.Resources().PutText(L"main.json", R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox"}})");
    return runtime.LoadFile(L"main.json") && runtime.Root() ? 0 : 1;
}
