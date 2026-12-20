#include <d2d1helper.h>
import ZufyUI.Core;
import ZufyUI.Widgets;
import ZufyUI.Data;
import ZufyUI.Professional;

int main() {
    ZufyUI::Color color = ZufyUI::Color::FromArgb(255, 16, 32, 48);
    ZufyUI::Rect rect{ 1.0f, 2.0f, 3.0f, 4.0f };
    auto button = std::make_shared<ZufyUI::Button>(L"Module");
    ZufyUI::TableView table;
    ZufyUI::Command command(L"Run", []() {});
    ZufyUI::ZSignal<int> signal;
    int observed = 0;
    auto connection = signal.connect([&](int value) { observed = value; });
    signal.Fire(7);
    connection.disconnect();
    const bool ok = color.a > 0.0f && rect.width == 3.0f && button &&
        table.GetRowCount() == 0 && command.Text() == L"Run" && command.Run() &&
        observed == 7;
    return ok ? 0 : 1;
}
