#pragma once
// Lowers declarative nodes to ordinary public ZufyUI controls.

#include "ZufyUI/declarative/Validation.h"
#include "ZufyUI/core/Window.h"
#include "ZufyUI/controls/BasicControls.h"
#include "ZufyUI/controls/ComboToggleControls.h"
#include "ZufyUI/controls/InputScrollingControls.h"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

using ActionMap = std::map<std::string, std::function<void()>>;

namespace detail {

using UiTextBox = ::ZufyUI::TextBox;
using UiLabel = ::ZufyUI::Label;
using UiButton = ::ZufyUI::Button;
using UiCheckBox = ::ZufyUI::CheckBox;
using UiToggleSwitch = ::ZufyUI::ToggleSwitch;
using UiSlider = ::ZufyUI::Slider;
using UiProgressBar = ::ZufyUI::ProgressBar;
using UiComboBox = ::ZufyUI::ComboBox;
using UiCard = ::ZufyUI::Card;

struct MountState : std::enable_shared_from_this<MountState> {
    ActionMap actions;
    std::shared_ptr<ConnectionGroup> group = std::make_shared<ConnectionGroup>();
    std::vector<std::function<void()>> releases;
    std::unordered_map<std::string, std::shared_ptr<UIElement>> elements;

    ~MountState() {
        if (group) group->disconnectAll();
        for (auto it = releases.rbegin(); it != releases.rend(); ++it) {
            if (*it) (*it)();
        }
    }
};

struct BindingGuard {
    std::shared_ptr<bool> flag;
    bool previous;
    explicit BindingGuard(std::shared_ptr<bool> value) : flag(std::move(value)), previous(*flag) { *flag = true; }
    ~BindingGuard() { *flag = previous; }
};

inline void AttachTextBinding(UIElement& element, TextBindingSource source, BindingMode mode, MountState& state) {
    auto* box = dynamic_cast<UiTextBox*>(&element);
    auto* label = dynamic_cast<UiLabel*>(&element);
    auto* button = dynamic_cast<UiButton*>(&element);
    if (!box && !label && !button) throw Error("text binding requires Label, Button or TextBox");
    if (!source.read || !source.subscribe) throw Error("incomplete text binding source");
    if (mode == BindingMode::TwoWay && (!box || !source.write)) throw Error("two-way text binding requires a writable TextBox source");

    auto guard = std::make_shared<bool>(false);
    auto update = [box, label, button, guard](const std::wstring& value) {
        BindingGuard active(guard);
        if (box) { if (box->GetText() != value) box->SetText(value); }
        else if (label) { if (label->GetText() != value) label->SetText(value); }
        else if (button && button->GetText() != value) button->SetText(value);
    };
    update(source.read());
    auto release = source.subscribe(update);
    if (!release) throw Error("text binding subscription failed");
    state.releases.push_back(std::move(release));

    if (mode == BindingMode::TwoWay) {
        box->TextChanged.connect([guard, write = source.write](const std::wstring& value) {
            if (*guard) return;
            BindingGuard active(guard);
            write(value);
        }, ConnectionThread::CurrentThread, state.group);
    }
}

inline void AttachBoolBinding(UIElement& element, BoolBindingSource source, BindingMode mode, MountState& state) {
    auto* check = dynamic_cast<UiCheckBox*>(&element);
    auto* toggle = dynamic_cast<UiToggleSwitch*>(&element);
    if (!check && !toggle) throw Error("boolean binding requires CheckBox or ToggleSwitch");
    if (!source.read || !source.subscribe) throw Error("incomplete boolean binding source");
    if (mode == BindingMode::TwoWay && !source.write) throw Error("two-way boolean binding requires a writable Var");

    auto guard = std::make_shared<bool>(false);
    auto update = [check, toggle, guard](bool value) {
        BindingGuard active(guard);
        if (check) { if (check->IsChecked() != value) check->SetChecked(value); }
        else if (toggle && toggle->IsOn() != value) toggle->SetOn(value);
    };
    update(source.read());
    auto release = source.subscribe(update);
    if (!release) throw Error("boolean binding subscription failed");
    state.releases.push_back(std::move(release));

    if (mode == BindingMode::TwoWay) {
        auto input = [guard, write = source.write](bool value) {
            if (*guard) return;
            BindingGuard active(guard);
            write(value);
        };
        if (check) check->Toggled.connect(input, ConnectionThread::CurrentThread, state.group);
        else toggle->Toggled.connect(input, ConnectionThread::CurrentThread, state.group);
    }
}

inline void AttachNumberBinding(UIElement& element, NumberBindingSource source, BindingMode mode, MountState& state) {
    auto* slider = dynamic_cast<UiSlider*>(&element);
    auto* progress = dynamic_cast<UiProgressBar*>(&element);
    if (!slider && !progress) throw Error("numeric binding requires Slider or ProgressBar");
    if (!source.read || !source.subscribe) throw Error("incomplete numeric binding source");
    if (mode == BindingMode::TwoWay && (!slider || !source.write)) {
        throw Error("two-way numeric binding requires a writable Slider Var");
    }

    auto guard = std::make_shared<bool>(false);
    auto update = [slider, progress, guard](float value) {
        BindingGuard active(guard);
        if (slider) { if (slider->GetValue() != value) slider->SetValue(value); }
        else if (progress) progress->SetValue(value);
    };
    update(source.read());
    auto release = source.subscribe(update);
    if (!release) throw Error("numeric binding subscription failed");
    state.releases.push_back(std::move(release));

    if (mode == BindingMode::TwoWay) {
        slider->ValueChanged.connect([guard, write = source.write](float value) {
            if (*guard) return;
            BindingGuard active(guard);
            write(value);
        }, ConnectionThread::CurrentThread, state.group);
    }
}

inline void AttachFlagBinding(UIElement& element, BoolBindingSource source, bool visible, MountState& state) {
    if (!source.read || !source.subscribe) throw Error("incomplete flag binding source");
    auto update = [&element, visible](bool value) {
        if (visible) element.SetVisible(value);
        else element.SetEnabled(value);
    };
    update(source.read());
    auto release = source.subscribe(update);
    if (!release) throw Error("flag binding subscription failed");
    state.releases.push_back(std::move(release));
}

inline std::wstring Wide(std::string_view value) {
    return std::wstring(value.begin(), value.end());
}

inline double NumberProp(const Props& props, const char* key) { return props.Find(key)->AsNumber(); }
inline bool BoolProp(const Props& props, const char* key) { return props.Find(key)->AsBool(); }

inline void ApplyProps(UIElement& element, const std::string& type, const Props& props) {
    if (auto* slider = dynamic_cast<UiSlider*>(&element)) {
        const float low = props.Find("min") ? static_cast<float>(props.Find("min")->AsNumber()) : 0.0f;
        const float high = props.Find("max") ? static_cast<float>(props.Find("max")->AsNumber()) : 100.0f;
        slider->SetRange(low, high);
    }
    for (const auto& [key, value] : props) {
        if (key == "width") element.SetWidth(static_cast<float>(value.AsNumber()));
        else if (key == "height") element.SetHeight(static_cast<float>(value.AsNumber()));
        else if (key == "minWidth") element.SetMinWidth(static_cast<float>(value.AsNumber()));
        else if (key == "minHeight") element.SetMinHeight(static_cast<float>(value.AsNumber()));
        else if (key == "maxWidth") element.SetMaxWidth(static_cast<float>(value.AsNumber()));
        else if (key == "maxHeight") element.SetMaxHeight(static_cast<float>(value.AsNumber()));
        else if (key == "fillWidth") element.SetFillWidth(value.AsBool());
        else if (key == "fillHeight") element.SetFillHeight(value.AsBool());
        else if (key == "visible") element.SetVisible(value.AsBool());
        else if (key == "enabled") element.SetEnabled(value.AsBool());
        else if (key == "tooltip") element.SetToolTip(value.AsString());
        else if (key == "margin") {
            const auto& edges = value.AsArray();
            element.SetMargin(Thickness(static_cast<float>(edges[0].AsNumber()), static_cast<float>(edges[1].AsNumber()),
                static_cast<float>(edges[2].AsNumber()), static_cast<float>(edges[3].AsNumber())));
        }
        else if (key == "spacing") {
            if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->SetSpacing(static_cast<float>(value.AsNumber()));
            else if (auto* row = dynamic_cast<RowBox*>(&element)) row->SetSpacing(static_cast<float>(value.AsNumber()));
        }
        else if (key == "padding") {
            if (auto* card = dynamic_cast<UiCard*>(&element)) card->SetPadding(static_cast<float>(value.AsNumber()));
            else if (auto* button = dynamic_cast<UiButton*>(&element)) button->SetPadding(static_cast<float>(value.AsNumber()));
        }
        else if (key == "cornerRadius") {
            if (auto* card = dynamic_cast<UiCard*>(&element)) card->SetCornerRadius(static_cast<float>(value.AsNumber()));
            else if (auto* button = dynamic_cast<UiButton*>(&element)) button->SetCornerRadius(static_cast<float>(value.AsNumber()));
        }
        else if (key == "text") {
            if (auto* label = dynamic_cast<UiLabel*>(&element)) label->SetText(value.AsString());
            else if (auto* button = dynamic_cast<UiButton*>(&element)) button->SetText(value.AsString());
            else if (auto* box = dynamic_cast<UiTextBox*>(&element)) box->SetText(value.AsString());
        }
        else if (key == "placeholder") {
            if (auto* box = dynamic_cast<UiTextBox*>(&element)) box->SetPlaceholder(value.AsString());
        }
        else if (key == "readOnly") {
            if (auto* box = dynamic_cast<UiTextBox*>(&element)) box->SetReadOnly(value.AsBool());
        }
        else if (key == "label") {
            if (auto* check = dynamic_cast<UiCheckBox*>(&element)) check->SetLabel(value.AsString());
            else if (auto* toggle = dynamic_cast<UiToggleSwitch*>(&element)) toggle->SetLabel(value.AsString());
        }
        else if (key == "checked") {
            if (auto* check = dynamic_cast<UiCheckBox*>(&element)) check->SetChecked(value.AsBool());
            else if (auto* toggle = dynamic_cast<UiToggleSwitch*>(&element)) toggle->SetOn(value.AsBool());
        }
        else if (key == "min" || key == "max") { /* Slider range is applied atomically above. */ }
        else if (key == "step") {
            if (auto* slider = dynamic_cast<UiSlider*>(&element)) slider->SetStep(static_cast<float>(value.AsNumber()));
        }
        else if (key == "snap") {
            if (auto* slider = dynamic_cast<UiSlider*>(&element)) slider->SetSnapToStep(value.AsBool());
        }
        else if (key == "value") {
            if (auto* slider = dynamic_cast<UiSlider*>(&element)) slider->SetValue(static_cast<float>(value.AsNumber()));
            else if (auto* progress = dynamic_cast<UiProgressBar*>(&element)) progress->SetValue(static_cast<float>(value.AsNumber()));
        }
        else if (key == "items") {
            if (auto* combo = dynamic_cast<UiComboBox*>(&element)) {
                std::vector<std::wstring> list;
                list.reserve(value.AsArray().size());
                for (const auto& item : value.AsArray()) list.push_back(item.AsString());
                combo->SetItems(list);
            }
        }
        else if (key == "selectedIndex") {
            if (auto* combo = dynamic_cast<UiComboBox*>(&element)) combo->SetSelectedIndex(static_cast<int>(value.AsNumber()));
        }
    }
    (void)type;
}

inline std::shared_ptr<UIElement> CreateElement(const std::string& type) {
    if (type == "Column") return std::make_shared<ColumnBox>();
    if (type == "Row") return std::make_shared<RowBox>();
    if (type == "Card") return std::make_shared<UiCard>();
    if (type == "Label") return std::make_shared<UiLabel>();
    if (type == "Button") return std::make_shared<UiButton>();
    if (type == "TextBox") return std::make_shared<UiTextBox>();
    if (type == "CheckBox") return std::make_shared<UiCheckBox>();
    if (type == "ToggleSwitch") return std::make_shared<UiToggleSwitch>();
    if (type == "Slider") return std::make_shared<UiSlider>();
    if (type == "ComboBox") return std::make_shared<UiComboBox>();
    if (type == "ProgressBar") return std::make_shared<UiProgressBar>();
    throw Error("Unknown component '" + type + "'");
}

inline std::shared_ptr<UIElement> BuildNode(const Node& node, MountState& state) {
    auto element = CreateElement(node.type);
    element->SetAutomationId(Wide(node.id));
    ApplyProps(*element, node.type, node.props);
    state.elements.emplace(node.id, element);

    for (const Node& child : node.children) {
        auto nativeChild = BuildNode(child, state);
        if (auto* column = dynamic_cast<ColumnBox*>(element.get())) column->AddChild(nativeChild);
        else if (auto* row = dynamic_cast<RowBox*>(element.get())) row->AddChild(nativeChild);
        else if (auto* card = dynamic_cast<UiCard*>(element.get())) card->SetContent(nativeChild);
        else throw Error("Component '" + node.type + "' does not accept children");
    }

    for (std::size_t i = 0; i < node.bindings.size(); ++i) {
        if (i >= node.runtimeHooks.size() || !node.runtimeHooks[i].install) {
            throw Error("Binding '" + node.bindings[i].source + "' has no runtime installer");
        }
        node.runtimeHooks[i].install(*element, state);
    }

    if (!node.actionName.empty()) {
        auto action = state.actions.find(node.actionName);
        if (action == state.actions.end() || !action->second) throw Error("Unknown action '" + node.actionName + "'");
        auto* button = dynamic_cast<UiButton*>(element.get());
        if (!button) throw Error("Actions are only supported on Button");
        std::weak_ptr<MountState> weak = state.weak_from_this();
        const std::string name = node.actionName;
        button->Clicked.connect([weak, name]() {
            auto keep = weak.lock();
            if (!keep) return;
            auto found = keep->actions.find(name);
            if (found == keep->actions.end() || !found->second) return;
            auto callback = found->second;
            callback();
        }, ConnectionThread::CurrentThread, state.group);
    }
    return element;
}

} // namespace detail

class Session {
public:
    Session() = default;
    Session(Session&&) noexcept = default;
    Session& operator=(Session&&) noexcept = default;
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    ~Session() = default;

    bool valid() const noexcept { return static_cast<bool>(impl_); }

    void close() noexcept { impl_.reset(); }

    std::shared_ptr<Layout> rootLayout() const { return impl_ ? impl_->root : nullptr; }

    std::shared_ptr<UIElement> native(const std::string& id) const {
        if (!impl_) return {};
        auto found = impl_->state->elements.find(id);
        return found == impl_->state->elements.end() ? nullptr : found->second;
    }

    template<class T>
    std::shared_ptr<T> native(const std::string& id) const {
        return std::dynamic_pointer_cast<T>(native(id));
    }

private:
    struct Impl {
        std::shared_ptr<detail::MountState> state;
        std::shared_ptr<Layout> root;
    };

    explicit Session(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
    friend Session mount(Window&, const Node&, ActionMap);

    std::unique_ptr<Impl> impl_;
};

inline Session mount(Window& window, const Node& node, ActionMap actions = {}) {
    detail::RequireValidForMount(node);
    auto state = std::make_shared<detail::MountState>();
    state->actions = std::move(actions);
    auto rootElement = detail::BuildNode(node, *state);
    auto root = std::dynamic_pointer_cast<Layout>(rootElement);
    if (!root) throw Error("root must lower to ColumnBox or RowBox");
    window.SetRootLayout(root);
    auto impl = std::make_unique<Session::Impl>();
    impl->state = std::move(state);
    impl->root = root;
    return Session(std::move(impl));
}

} // namespace ZufyUI::decl
