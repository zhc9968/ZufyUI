#pragma once
#include "ZufyUI/controls/BasicControls.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>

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

    namespace viewcore {

    struct SizeRange {
        float minimum = 1.0f;
        float maximum = 4096.0f;

        float Clamp(float value) const {
            const float lo = max(1.0f, minimum);
            const float hi = max(lo, maximum);
            return clamp(value, lo, hi);
        }
    };

    inline SizeRange MakeSizeRange(float minimum, float maximum) {
        SizeRange range;
        range.minimum = max(1.0f, minimum);
        range.maximum = max(range.minimum, maximum);
        return range;
    }

    inline Size MeasureTextBounds(const std::wstring& text, const FontSpec& spec,
                                  float width = 10000.0f, float height = 10000.0f,
                                  bool noWrap = true) {
        if (text.empty()) return Size(0.0f, 0.0f);
        IDWriteTextFormat* format = FontManager::Instance().GetFormat(spec);
        if (!format) return Size(0.0f, 0.0f);
        auto layout = FontManager::Instance().GetStyledLayout(
            text, format, max(1.0f, width), max(1.0f, height),
            noWrap, 0, 0, 0.0f, 0);
        if (!layout) return Size(0.0f, 0.0f);
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        return Size(metrics.width, metrics.height);
    }

    inline std::wstring ExceptionMessage(std::exception_ptr error) {
        if (!error) return {};
        try {
            std::rethrow_exception(error);
        }
        catch (const std::exception& ex) {
            const char* what = ex.what();
            if (!what || !*what) return L"Async load failed";
            int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, what, -1, nullptr, 0);
            UINT codePage = CP_UTF8;
            DWORD flags = MB_ERR_INVALID_CHARS;
            if (length <= 0) {
                codePage = CP_ACP;
                flags = 0;
                length = MultiByteToWideChar(codePage, flags, what, -1, nullptr, 0);
            }
            if (length <= 1) return L"Async load failed";
            std::wstring text((size_t)length, L'\0');
            MultiByteToWideChar(codePage, flags, what, -1, text.data(), length);
            text.resize((size_t)length - 1);
            return text;
        }
        catch (...) {
            return L"Async load failed";
        }
    }

    // Per-view row metric store shared by ListView / TableView / TreeView.
    // Fixed-height views stay O(1) with no per-row allocation. Enabling
    // variable heights materializes a Fenwick tree so visible-row height
    // updates and y-to-row lookup remain O(log n) instead of rebuilding an
    // O(n) prefix array on every scroll or content resize.
    class RowMetrics {
    public:
        void Reset(int count, float extent) {
            count_ = max(0, count);
            uniform_ = max(1.0f, extent);
            variable_ = false;
            extents_.clear();
            bit_.clear();
        }

        void ResetVariable(int count, float extent) {
            count_ = max(0, count);
            uniform_ = max(1.0f, extent);
            variable_ = false;
            extents_.assign((size_t)count_, uniform_);
            RebuildBit();
        }

        void ResetExtents(const std::vector<float>& extents, float defaultExtent) {
            uniform_ = max(1.0f, defaultExtent);
            count_ = (int)extents.size();
            extents_.resize((size_t)count_);
            variable_ = false;
            for (int i = 0; i < count_; ++i) {
                const float value = max(1.0f, extents[(size_t)i]);
                extents_[(size_t)i] = value;
                if (fabs(value - uniform_) >= 0.0001f) variable_ = true;
            }
            if (variable_) RebuildBit();
            else bit_.clear();
        }

        void SetDefaultExtent(float extent) {
            uniform_ = max(1.0f, extent);
            if (variable_) {
                for (float& value : extents_) value = uniform_;
                RebuildBit();
            }
        }

        void SetExtent(int index, float extent) {
            if (index < 0 || index >= count_) return;
            extent = max(1.0f, extent);
            if (!variable_) {
                if (fabs(extent - uniform_) < 0.0001f) return;
                extents_.assign((size_t)count_, uniform_);
                RebuildBit();
                variable_ = true;
            }
            const float old = extents_[(size_t)index];
            if (fabs(old - extent) < 0.0001f) return;
            extents_[(size_t)index] = extent;
            for (int i = index + 1; i <= count_; i += i & -i)
                bit_[(size_t)i] += extent - old;
        }

        int Count() const { return count_; }
        float DefaultExtent() const { return uniform_; }
        bool IsVariable() const { return variable_; }

        float ExtentAt(int index) const {
            if (index < 0 || index >= count_) return uniform_;
            return variable_ ? extents_[(size_t)index] : uniform_;
        }

        float Top(int index) const {
            if (count_ <= 0 || index <= 0) return 0.0f;
            if (index >= count_) return Total();
            return Prefix(index);
        }

        float Total() const {
            if (count_ <= 0) return 0.0f;
            return variable_ ? Prefix(count_) : uniform_ * (float)count_;
        }

        // Row containing y, or -1 when y is outside [0, Total()).
        int RowAt(float y) const {
            if (count_ <= 0 || y < 0.0f || y >= Total()) return -1;
            if (!variable_) {
                int index = (int)(y / uniform_);
                return index >= 0 && index < count_ ? index : -1;
            }
            int index = 0;
            float sum = 0.0f;
            int step = 1;
            while ((step << 1) <= count_) step <<= 1;
            for (; step > 0; step >>= 1) {
                const int next = index + step;
                if (next <= count_ && sum + bit_[(size_t)next] <= y) {
                    index = next;
                    sum += bit_[(size_t)next];
                }
            }
            return index < count_ ? index : -1;
        }

        // First row whose bottom is strictly after y. Returns Count() at/past end.
        int FirstBottomAfter(float y) const {
            if (count_ <= 0) return 0;
            if (y < 0.0f) return 0;
            if (y >= Total()) return count_;
            const int row = RowAt(y);
            return row < 0 ? count_ : row;
        }

        // Last row whose top is strictly before y. Returns -1 at/before start.
        int LastTopBefore(float y) const {
            if (count_ <= 0 || y <= 0.0f) return -1;
            if (y >= Total()) return count_ - 1;
            if (!variable_) {
                int index = (int)(y / uniform_) - ((fmod(y, uniform_) == 0.0f) ? 1 : 0);
                return clamp(index, -1, count_ - 1);
            }
            const int row = RowAt(y);
            if (row < 0) return count_ - 1;
            return Top(row) < y ? row : row - 1;
        }

    private:
        float Prefix(int count) const {
            if (!variable_) return uniform_ * (float)max(0, count);
            float sum = 0.0f;
            for (int i = min(count, count_); i > 0; i -= i & -i)
                sum += bit_[(size_t)i];
            return sum;
        }

        void RebuildBit() {
            bit_.assign((size_t)count_ + 1, 0.0f);
            for (int i = 1; i <= count_; ++i) {
                bit_[(size_t)i] += extents_[(size_t)i - 1];
                const int parent = i + (i & -i);
                if (parent <= count_) bit_[(size_t)parent] += bit_[(size_t)i];
            }
        }

        int count_ = 0;
        float uniform_ = 1.0f;
        bool variable_ = false;
        std::vector<float> extents_;
        std::vector<float> bit_;
    };

    // A source-index interval understood by the existing contiguous
    // AsyncRowFetcher / AsyncCellFetcher providers.
    struct SourceRange {
        int first = 0;
        int last = -1;
        bool empty() const { return last < first; }
        int count() const { return empty() ? 0 : last - first + 1; }
    };

    // Convert the source keys that are actually visible into provider ranges.
    // Sorting/filtering can make view order very different from source order,
    // so taking only view_[first]..view_[last] is incorrect. Dense sequential
    // views keep the old aggressive preload; sparse/reordered views get small
    // independent windows instead of fetching one huge bounding interval.
    inline std::vector<SourceRange> PlanSourceRanges(
        std::vector<int> keys,
        int valueCount,
        int mergeGap = 8,
        int densePreload = 64,
        int sparsePreload = 4) {
        std::vector<SourceRange> raw;
        if (valueCount <= 0 || keys.empty()) return raw;
        keys.erase(std::remove_if(keys.begin(), keys.end(), [valueCount](int k) {
            return k < 0 || k >= valueCount;
        }), keys.end());
        if (keys.empty()) return raw;
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

        mergeGap = max(0, mergeGap);
        densePreload = max(0, densePreload);
        sparsePreload = max(0, sparsePreload);
        for (int key : keys) {
            if (raw.empty() || key - raw.back().last > mergeGap) {
                raw.push_back({ key, key });
            } else {
                raw.back().last = key;
            }
        }

        // A dense viewport (for example the original 0..N ordering) keeps the
        // existing generous overscan. Reordered/filtered keys only preload a
        // few neighbors so random permutations cannot collapse into a giant
        // request spanning thousands of unrelated source rows.
        const bool dense = raw.size() == 1 &&
            raw.front().count() <= max(1, (int)keys.size() * 2);
        const int pad = dense ? densePreload : sparsePreload;
        std::vector<SourceRange> out;
        out.reserve(raw.size());
        for (SourceRange r : raw) {
            r.first = max(0, r.first - pad);
            r.last = min(valueCount - 1, r.last + pad);
            if (!out.empty() && r.first <= out.back().last + 1)
                out.back().last = max(out.back().last, r.last);
            else
                out.push_back(r);
        }
        return out;
    }

    inline bool SourceRangesContain(const std::vector<SourceRange>& ranges, int source) {
        for (const auto& r : ranges) {
            if (source >= r.first && source <= r.last) return true;
        }
        return false;
    }

    inline bool SameSourceRanges(const std::vector<SourceRange>& a,
                                 const std::vector<SourceRange>& b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i)
            if (a[i].first != b[i].first || a[i].last != b[i].last) return false;
        return true;
    }

    } // namespace viewcore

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
