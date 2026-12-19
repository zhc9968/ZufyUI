#pragma once
#include "ZufyUI/controls/ExtraFormControls.h"
#include <cstring>

namespace ZufyUI {

    struct ViewLabelData {
        std::wstring text;
        std::vector<LabelRun> runs;
        Icon icon = Icon::None;
        float iconSize = 0.0f;
        Color iconColor = Color(0.0f, 0.0f, 0.0f, 0.0f);
        Color textColor = Color(0.0f, 0.0f, 0.0f, 0.0f);
    };
    inline std::wstring ViewLabelText(const ViewLabelData& d) {
        if (d.runs.empty()) return d.text;
        std::wstring s;
        for (auto& r : d.runs) s += r.text;
        return s;
    }
    inline void ApplyViewLabel(Label& lb, const ViewLabelData& d) {
        lb.ClearChildren();
        lb.SetImage(nullptr);
        lb.SetIcon(d.icon == Icon::None ? Icon::None : d.icon, d.iconSize);
        lb.SetIconColor(d.iconColor);
        if (!d.runs.empty()) lb.SetRichText(d.runs);
        else lb.SetTextFast(d.text);
        if (d.textColor.a > 0.0f) lb.SetTextColor(d.textColor);
    }
    struct AsyncLabelBatch {
        int first = 0;
        std::vector<ViewLabelData> rows;
    };
    using AsyncLabelFetcher = std::function<AsyncLabelBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;
    struct AsyncCellBatch {
        int first = 0;
        int cols = 0;
        std::vector<std::vector<ViewLabelData>> rows;
    };
    using AsyncCellFetcher = std::function<AsyncCellBatch(int first, int count, AsyncCancelToken, AsyncProgress)>;

} // namespace ZufyUI
