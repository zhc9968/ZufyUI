#pragma once
#include "ZufyUI/core/Application.h"

namespace ZufyUI {
// Imperative input-layer router for custom-drawn surfaces. Regions are in
// client DIP and the layer stack is owned by the UI thread.
class InputLayers {
public:
    enum class Policy { Auto, Modal, NonModal, PassThrough, Shared, Observe, Custom };
    enum class Channel { Hover, Press, Wheel, Drag, Capture, Focus, Keyboard, Touch, Count };
    struct Key {
        uint64_t layer = 0, id = 0;
        bool operator==(const Key&) const = default;
        explicit operator bool() const { return id != 0; }
    };
    struct Region {
        uint64_t id = 0;
        Rect bounds;
        HitShape::Test shape{};
        bool focusable = true;
    };
    struct Layer {
        uint64_t id = 0;
        Policy policy = Policy::Auto;
        std::vector<Region> regions;
        Policy channels[static_cast<size_t>(Channel::Count)]{};
        std::function<Policy(Channel, float, float)> route;
        void SetPolicy(Channel channel, Policy value) {
            if (channel < Channel::Count) channels[static_cast<size_t>(channel)] = value;
        }
    };
    struct Result {
        Key target;
        std::vector<Key> shared, observers;
        bool blocked = false;
        bool Contains(Key key) const {
            return key && (target == key ||
                std::find(shared.begin(), shared.end(), key) != shared.end());
        }
    };

private:
    struct Entry { Layer layer; Key restore; };
    std::vector<Entry> stack_;
    Key down_, capture_, focus_;
    float x_ = 0.0f, y_ = 0.0f;
    bool inside_ = false;
    Result hover_;

    static bool Valid(const std::vector<Region>& regions) {
        std::unordered_set<uint64_t> ids;
        for (const auto& r : regions)
            if (!r.id || !ids.insert(r.id).second) return false;
        return true;
    }
    static Policy Resolve(const Layer& layer, Channel channel, float x, float y) {
        Policy p = layer.channels[static_cast<size_t>(channel)];
        if (p == Policy::Auto) p = layer.policy;
        if (p == Policy::Custom)
            p = layer.route ? layer.route(channel, x, y) : Policy::PassThrough;
        return p == Policy::Custom ? Policy::PassThrough : p;
    }
    bool Eligible(Key key, Channel channel) const {
        if (!key) return false;
        for (auto i = stack_.rbegin(); i != stack_.rend(); ++i) {
            const auto& layer = i->layer;
            const Policy policy = Resolve(layer, channel, x_, y_);
            if (policy == Policy::Observe || policy == Policy::PassThrough) continue;
            if (layer.id == key.layer) {
                for (const auto& region : layer.regions)
                    if (region.id == key.id)
                        return channel != Channel::Focus || region.focusable;
                return false;
            }
            if (policy == Policy::Modal) return false;
        }
        return false;
    }
    void Refresh() {
        if (!Eligible(down_, Channel::Press)) Cancel();
        if (!Eligible(capture_, Channel::Capture)) capture_ = {};
        if (!Eligible(focus_, Channel::Focus)) focus_ = {};
        hover_ = inside_ ? Route(Channel::Hover, x_, y_) : Result{};
    }

public:
    bool Push(Layer layer) {
        if (!layer.id || !Valid(layer.regions)) return false;
        for (const auto& entry : stack_)
            if (entry.layer.id == layer.id) return false;
        const bool modal = Resolve(layer, Channel::Focus, x_, y_) == Policy::Modal;
        stack_.push_back({ std::move(layer), focus_ });
        Refresh();
        if (modal && !focus_) Tab(false);
        return true;
    }
    bool Pop(uint64_t layer) {
        if (stack_.empty() || stack_.back().layer.id != layer) return false;
        const Key previous = stack_.back().restore;
        stack_.pop_back();
        Refresh();
        if (!focus_ && Eligible(previous, Channel::Focus)) focus_ = previous;
        return true;
    }
    bool Replace(uint64_t layer, std::vector<Region> regions) {
        for (auto& entry : stack_) {
            if (entry.layer.id != layer) continue;
            if (!Valid(regions)) return false;
            entry.layer.regions = std::move(regions);
            Refresh();
            return true;
        }
        return false;
    }
    Result Route(Channel channel, float x, float y) const {
        Result out;
        if (channel >= Channel::Count) return out;
        for (auto i = stack_.rbegin(); i != stack_.rend(); ++i) {
            const auto& layer = i->layer;
            const Policy policy = Resolve(layer, channel, x, y);
            if (policy == Policy::PassThrough) continue;
            for (auto r = layer.regions.rbegin(); r != layer.regions.rend(); ++r) {
                const Rect& b = r->bounds;
                if (b.width <= 0.0f || b.height <= 0.0f || !b.Contains(x, y)) continue;
                if (r->shape && !r->shape(x - b.x, y - b.y, b.width, b.height)) continue;
                const Key key{ layer.id, r->id };
                if (policy == Policy::Observe) out.observers.push_back(key);
                else if (policy == Policy::Shared) out.shared.push_back(key);
                else { out.target = key; return out; }
                break;
            }
            if (policy == Policy::Modal) {
                out.blocked = true;
                break;
            }
        }
        if (!out.shared.empty() && !out.blocked) {
            out.target = out.shared.front();
            out.shared.erase(out.shared.begin());
        }
        return out;
    }
    const Result& Move(float x, float y) {
        x_ = x; y_ = y; inside_ = true;
        hover_ = Route(Channel::Hover, x, y);
        return hover_;
    }
    void Leave() { inside_ = false; hover_ = {}; }
    const Result& Hover() const { return hover_; }
    Key Pressed() const { return down_; }
    Key Captured() const { return capture_; }
    Key Focused() const { return focus_; }
    Key KeyboardTarget() const { return Eligible(focus_, Channel::Keyboard) ? focus_ : Key{}; }
    bool Focus(Key key) {
        if (key && !Eligible(key, Channel::Focus)) return false;
        focus_ = key;
        return true;
    }
    bool Tab(bool backward = false) {
        std::vector<Key> list;
        for (auto i = stack_.rbegin(); i != stack_.rend(); ++i) {
            const auto& layer = i->layer;
            const Policy policy = Resolve(layer, Channel::Focus, x_, y_);
            if (policy == Policy::Observe || policy == Policy::PassThrough) continue;
            for (const auto& region : layer.regions)
                if (region.focusable) list.push_back({ layer.id, region.id });
            if (policy == Policy::Modal) break;
        }
        if (list.empty()) return false;
        auto it = std::find(list.begin(), list.end(), focus_);
        if (backward)
            focus_ = it == list.begin() ? list.back() : *std::prev(it);
        else
            focus_ = it == list.end() || std::next(it) == list.end()
                ? list.front() : *std::next(it);
        return true;
    }
    Result Down(float x, float y) {
        Move(x, y);
        auto hit = Route(Channel::Press, x, y);
        down_ = hit.target;
        capture_ = Eligible(down_, Channel::Capture) ? down_ : Key{};
        if (down_) Focus(down_);
        return hit;
    }
    Key Up(float x, float y) {
        Move(x, y);
        Key click = Route(Channel::Press, x, y).target;
        if (click != down_) click = {};
        Cancel();
        return click;
    }
    void Cancel() { down_ = {}; capture_ = {}; }
};
}
