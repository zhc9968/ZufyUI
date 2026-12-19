#pragma once
#include "ZufyUI/core/PageHost.h"

namespace ZufyUI {

    // ========== 右键菜单 ==========
    enum class MenuRowLayout { Inline, IconTop };
    enum class MenuRowWidth { Equal, ContentFit };
    struct MenuRowOptions {
        int columns = 0;
        float gap = 4.0f;
        float minItemWidth = 72.0f;
        float maxItemWidth = 180.0f;
        float inlineHeight = 34.0f;
        float iconTopHeight = 56.0f;
        float iconSize = 18.0f;
        float iconTopSize = 22.0f;
        MenuRowLayout layout = MenuRowLayout::Inline;
        MenuRowWidth width = MenuRowWidth::Equal;
        bool showShortcuts = false;
    };

    class MenuItem {
    public:
        enum class Type { Normal, Separator, Submenu, Row };
        std::wstring text;
        ZSignal<> Clicked;        // 菜单项被点击（可用 Connect 连接）
        std::shared_ptr<Menu> submenu;
        Type type = Type::Normal;
        bool enabled = true;
        std::shared_ptr<UIElement> icon; // 前向声明即可

        // ---- 增强字段 ----
        int id = 0;                   // 命令 id（配合 Menu::ItemSelected）
        bool checkable = false;       // 显示勾选列
        bool checked = false;         // 勾选状态
        bool radio = false;           // 单选（同菜单内互斥）
        bool isDefault = false;       // 默认项：加粗 + 回车触发
        bool danger = false;          // 危险项：红字
        std::wstring shortcut;        // 右侧快捷键提示（仅展示）
        std::optional<Color> bgColor;   // 该项自定义背景色（带圆角）
        std::optional<Color> textColor; // 该项自定义文字色
        std::optional<FontSpec> font;   // 该项自定义字体（缺省用 Menu::font）

        // 横向菜单行：Type::Row 时使用，子项只能是 Normal / Submenu。
        std::vector<std::shared_ptr<MenuItem>> children;
        MenuRowOptions rowOptions;

        void SetGlyphIcon(Icon icon, float size = 0.0f);
        void SetImageIcon(std::shared_ptr<Image> image, float width = 0.0f, float height = 0.0f);
    };

    class Menu : public std::enable_shared_from_this<Menu> {
    public:
        inline static FontSpec DefaultFont{};   // 全局默认菜单字体（应用可统一设置）
        void AddItem(const std::wstring& text, std::function<void()> callback = nullptr, int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            if (callback) item->Clicked.connect(callback);
            items.push_back(item);
        }
        // 勾选/单选项；onToggle 收到切换后的状态
        void AddCheckItem(const std::wstring& text, bool checked) { AddCheckItemImpl(text, checked, nullptr, 0, false); }
        void AddCheckItemCb(const std::wstring& text, bool checked, std::function<void(bool)> onToggle) { AddCheckItemImpl(text, checked, std::move(onToggle), 0, false); }
        void AddCheckItemRadio(const std::wstring& text, bool checked, std::function<void(bool)> onToggle) { AddCheckItemImpl(text, checked, std::move(onToggle), 0, true); }
        void AddCheckItemImpl(const std::wstring& text, bool checked,
                          std::function<void(bool)> onToggle, int id, bool radio) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            item->checkable = true;
            item->checked = checked;
            item->radio = radio;
            if (onToggle) {
                std::weak_ptr<MenuItem> weak = item;
                item->Clicked.connect([weak, onToggle = std::move(onToggle)]() {
                    if (auto current = weak.lock()) onToggle(current->checked);
                });
            }
            items.push_back(item);
        }
        void AddSeparator() {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Separator;
            items.push_back(item);
        }
        void AddSubmenu(const std::wstring& text, std::shared_ptr<Menu> submenu, int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Submenu;
            item->text = text;
            item->submenu = submenu;
            item->id = id;
            items.push_back(item);
        }
        static std::shared_ptr<MenuItem> MakeItem(const std::wstring& text,
                                                  std::function<void()> callback = nullptr,
                                                  int id = 0) {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Normal;
            item->text = text;
            item->id = id;
            if (callback) item->Clicked.connect(std::move(callback));
            return item;
        }
        static std::shared_ptr<MenuItem> MakeSeparator() {
            auto item = std::make_shared<MenuItem>();
            item->type = MenuItem::Type::Separator;
            return item;
        }
        void AddRow(std::vector<std::shared_ptr<MenuItem>> children,
                    MenuRowOptions options = {}) {
            if (children.empty()) return;
            auto row = std::make_shared<MenuItem>();
            row->type = MenuItem::Type::Row;
            row->children = std::move(children);
            row->rowOptions = options;
            items.push_back(std::move(row));
        }
        std::vector<std::shared_ptr<MenuItem>> items;
        std::function<void(Menu&)> onOpening;   // 弹出前回调：可现场改勾选/启用/文字
        std::function<void()> onClosed;         // 弹出层关闭后回调（如 MenuBar 复位“展开”态）
        ZSignal<int> ItemSelected;              // 任一普通项被点（带 id；回调之外的另一条路）
        FontSpec font = DefaultFont;            // 菜单字体（默认与框架一致，可设）
        static void SetDefaultFont(const FontSpec& f) { DefaultFont = f; }

        // 独立弹出：不绑定任何窗口（典型用途：托盘图标右键菜单）。
        // 坐标为屏幕像素；会先关掉上一个独立菜单。
        void ShowAt(int screenX, int screenY);
        void ShowAtCursor();
    };

} // namespace ZufyUI
