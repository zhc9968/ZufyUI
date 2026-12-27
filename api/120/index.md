###block_green_start
**推荐**

- MarkdownView 用标准 setter 更新文本；节点图通过 padding/alignment API 调文字而不改绘制内部。
###block_green_end

###block_orange_start
**警告**

- 行内代码目前是语义分色；真实嵌入只读控件仍是延后项，不要宣称支持复制框。
###block_orange_end

- `MarkdownView` 解析常见行内/块级语法与围栏代码；`DiagramCanvas` 开放节点文字边距和对齐 API。

```cpp
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
```