###block_green_start
**Recommended**

- Update MarkdownView through its text setter; tune DiagramCanvas node text with padding/alignment APIs.
###block_green_end

###block_orange_start
**Warning**

- Inline code is syntax-coloured only; embedding a read-only selectable control remains deferred.
###block_orange_end

- MarkdownView parses common inline/block syntax and fenced code; DiagramCanvas exposes node text padding and alignment APIs.

```cpp
class DiagramCanvas : public UIElement {
public:
    void SetNodeTextPadding(float padding); float GetNodeTextPadding() const;
    void SetNodeTextAlignment(Label::HAlign); Label::HAlign GetNodeTextAlignment() const;
    int AddNode(std::wstring title, float x, float y);
    bool Link(int from, int to); bool Selected(int index) const;
};
```