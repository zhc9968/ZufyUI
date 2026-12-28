###block_green_start
**推荐**

- 普通项、复选项、单选项、子菜单和横向 Row 用现成工厂；动作放 Clicked 或菜单回调。
###block_green_end

###block_orange_start
**警告**

- 菜单项回调可能打开模态框；框架会排队派发以避免在菜单析构栈上直接重入。
###block_orange_end

```cpp
enum class Type { Normal, Separator, Submenu, Row };
enum class MenuRowLayout { Inline, IconTop };
enum class MenuRowWidth { Equal, ContentFit };
struct MenuRowOptions {
    int columns = 0;   float gap = 4.0f;   float minItemWidth = 72.0f;   float maxItemWidth = 180.0f;
    float inlineHeight = 32.0f;   float iconTopHeight = 64.0f;
    float iconSize = 18.0f;   float iconTopSize = 24.0f;
    MenuRowLayout layout = MenuRowLayout::Inline;   MenuRowWidth width = MenuRowWidth::Equal;
    bool showShortcuts = false;
};
std::wstring text;   ZSignal<> Clicked;   std::shared_ptr<Menu> submenu;
Type type = Normal;   bool enabled = true;   int id = 0;
bool checkable = false, checked = false, radio = false, isDefault = false, danger = false;
std::wstring shortcut;   std::optional<Color> bgColor, textColor;   std::optional<FontSpec> font;
std::shared_ptr<UIElement> icon;
std::vector<std::shared_ptr<MenuItem>> children;   MenuRowOptions rowOptions;
void SetGlyphIcon(Icon, float size = 0.0f);   void SetImageIcon(std::shared_ptr<Image>, float w = 0, float h = 0);
```