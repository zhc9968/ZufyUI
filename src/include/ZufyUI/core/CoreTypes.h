#pragma once
#include "ZufyUI/core/StyleBridge.h"

namespace ZufyUI {

    // ---------- 无障碍角色（映射到 UIA ControlType；此处不依赖 uiautomation 头）----------
    enum class AccessibleRole {
        None = 0, Button, Text, Edit, CheckBox, RadioButton, ComboBox, Slider, ProgressBar,
        List, ListItem, Tree, TreeItem, Tab, TabItem, Menu, MenuItem, ScrollBar, Window,
        Group, Document, DataGrid, ToolTip
    };

    // ---------- 拖放（阶段 1：接收拖入）----------
    // 拖入数据包装（只读）。在 OnDrag*/OnDrop 里用它读取内容。
    class DragData {
    public:
        DragData() = default;
        explicit DragData(IDataObject* obj) : obj_(obj) {}
        bool Valid() const { return obj_ != nullptr; }
        IDataObject* Object() const { return obj_.Get(); }
        bool HasText() const;
        std::wstring GetText() const;
        bool HasFiles() const;
        std::vector<std::wstring> GetFiles() const;
        bool HasFormat(const wchar_t* formatName) const;                        // 注册的自定义格式名
        bool GetFormatData(const wchar_t* formatName, std::vector<BYTE>& out) const;
    private:
        ComPtr<IDataObject> obj_;
    };

    // 拖放事件参数（x,y 为相对该元素的 DIP 坐标；目标可改 effect 做反馈）
    struct DragEventArgs {
        const DragData& data;
        float x = 0.0f, y = 0.0f;
        DWORD allowed  = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK;   // 源允许的落点效果
        DWORD effect   = DROPEFFECT_NONE;                                        // 目标可改
        DWORD keyState = 0;                                                      // MK_*
    };

    // 命中形状谓词统一使用元素局部 DIP 坐标。可把透明空洞交还给下层，
    // 也可让圆角、椭圆、多边形、Direct2D 几何或透明位图蒙版成为真实点击区域。
    struct HitShape {
        using Test = std::function<bool(float, float, float, float)>;
        static Test Rounded(float radius) {
            return [radius](float x, float y, float w, float h) {
                const float r = clamp(radius, 0.0f, min(w, h) * 0.5f);
                const float dx = x - clamp(x, r, w - r);
                const float dy = y - clamp(y, r, h - r);
                return dx * dx + dy * dy <= r * r;
            };
        }
        static Test Ellipse(bool circle = false) {
            return [circle](float x, float y, float w, float h) {
                const float dx = (2.0f * x - w) / max(1.0f, circle ? min(w, h) : w);
                const float dy = (2.0f * y - h) / max(1.0f, circle ? min(w, h) : h);
                return dx * dx + dy * dy <= 1.0f;
            };
        }
        static Test Polygon(std::vector<D2D1_POINT_2F> points) {
            return [p = std::move(points)](float x, float y, float, float) {
                if (p.size() < 3) return false;
                bool inside = false;
                for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
                    const auto& a = p[i];
                    const auto& b = p[j];
                    if ((a.y > y) != (b.y > y) &&
                        x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
                        inside = !inside;
                }
                return inside;
            };
        }
        static Test Geometry(ComPtr<ID2D1Geometry> path) {
            return [path = std::move(path)](float x, float y, float, float) {
                BOOL hit = FALSE;
                return path && SUCCEEDED(path->FillContainsPoint(
                    D2D1::Point2F(x, y), nullptr, 0.25f, &hit)) && hit;
            };
        }
        static Test AlphaMask(UINT width, UINT height, std::vector<BYTE> alpha,
                              BYTE threshold = 1) {
            return [=, pixels = std::move(alpha)](float x, float y, float w, float h) {
                if (!width || !height ||
                    (uint64_t)width * height != pixels.size() ||
                    !(x >= 0.0f && y >= 0.0f && x < w && y < h))
                    return false;
                const size_t ix = min((size_t)(width - 1),
                    (size_t)((double)x * width / max(1.0f, w)));
                const size_t iy = min((size_t)(height - 1),
                    (size_t)((double)y * height / max(1.0f, h)));
                return pixels[iy * width + ix] >= threshold;
            };
        }
    };


} // namespace ZufyUI
