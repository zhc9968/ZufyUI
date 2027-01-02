#pragma once
// Declarative zufyui.ui.v1 runtime: Load/LoadFile/Apply, keyed control reuse,
// ViewModel bindings/actions, responsive layout and UI-timer hot reload.
// It is an optional companion layer and only uses public ZufyUI APIs.

#include "ZufyUI/declarative/runtime/Controls.h"
#include "ZufyUI/declarative/runtime/Modules.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace ZufyUI::decl {

namespace runtime_detail {

class Runtime {
public:
    using Str = std::wstring;
    using Path = std::filesystem::path;

    explicit Runtime(Window& window) : window_(&window), model_(std::make_shared<ViewModel>()) {}
    // Mount the declarative tree directly into an existing LayoutHost in the
    // target Window's composition tree. This is intended for in-window tools
    // such as the designer preview: no owned window, child HWND or second
    // DirectComposition surface is created.
    Runtime(Window& window, LayoutHost& host)
        : window_(&window), mountHost_(&host), model_(std::make_shared<ViewModel>()) {}
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;
    ~Runtime() {
        StopWatching();
        DisconnectBindings();
        if (previous_) {
            auto root = controls_.contains(previous_->root) ? controls_.at(previous_->root) : Element{};
            if (root) {
                if (mountHost_ && mountHost_->GetContent() == root) mountHost_->SetContent(nullptr);
                else if (window_ && window_->GetRootLayout() == root) {
                    // Window has no public null-root setter. Replacing it with an
                    // empty layout detaches the runtime-owned tree (and clears
                    // every window-side raw pointer) before unmount callbacks.
                    window_->SetRootLayout(std::make_shared<ColumnBox>());
                }
            }
            for (const auto& [id, node] : previous_->nodes) {
                if (node.definition->unmount && controls_.contains(id)) {
                    try { node.definition->unmount(*controls_.at(id)); } catch (...) {}
                }
            }
        }
    }

    ResourceManager& Resources() const { return *resources_; }
    std::shared_ptr<ResourceManager> SharedResources() const { return resources_; }
    void SetResources(std::shared_ptr<ResourceManager> resources) {
        Require(resources && !loading_ && !watching_, L"Set resources before starting a watch");
        resources_ = std::move(resources);
    }
    // Retry a missing/broken first document without starting a new timer on every failure.
    void SetWaitForResources(bool enabled) noexcept { waitForResources_ = enabled; }

    Window& TargetWindow() const { return *window_; }
    ViewModel& Model() const { return *model_; }

    // Fired only after a successful watched-file reload (never on initial load).
    ZSignal<> Reloaded;

    void OnCommand(const Str& name, std::function<void()> function) {
        model_->OnCommand(name, std::move(function));
        RefreshCommandDiagnostics();
    }
    void Action(const Str& name, std::function<void()> function) {
        model_->OnCommand(name, std::move(function));
        RefreshCommandDiagnostics();
    }
    template<class F>
        requires (std::is_invocable_v<F&, const EventContext&> && !std::is_invocable_v<F&>)
    void Action(const Str& name, F&& function) {
        model_->OnEvent(name, std::forward<F>(function));
        RefreshCommandDiagnostics();
    }
    std::function<void()> Action(const Str& name) const {
        std::weak_ptr<ViewModel> weak = model_;
        return [weak, name]() {
            if (auto owner = weak.lock()) owner->Invoke(name);
        };
    }
    void Invoke(const Str& name) const { model_->Invoke(name); }

    bool Load(std::wstring_view source) {
        if (loading_) return false;
        if (watching_) StopWatching();
        struct Guard {
            bool& value;
            ~Guard() { value = false; }
        } guard{ loading_ };
        loading_ = true;
        ++attempts_;
        try {
            Json data = Reader{ source }.Read();
            Modules::Tokens{}.Apply(data);
            Install(data);
            modules_ = {};
            waiting_ = false;
            stamps_.clear();
            error_.clear();
            ++applied_;
            revision_ = applied_;
            contentHash_ = Digest(WideToUtf8(std::wstring(source)));
            UpdateStatus();
            return true;
        } catch (const ResourceError& failure) {
            error_ = failure.detail;
        } catch (const Str& failure) {
            error_ = failure;
        } catch (const RuntimeFailure& failure) {
            error_ = failure.detail;
        } catch (const std::exception& failure) {
            error_ = Wide(failure.what());
        } catch (...) {
            error_ = L"Unexpected error while loading UI";
        }
        UpdateStatus();
        return false;
    }

    // Community-style alias for callers that describe parsing as applying a document.
    bool Apply(std::wstring_view source) { return Load(source); }

    bool LoadFile(const Path& path) {
        if (loading_) return false;
        const auto requested = Pin(path);
        if (watching_ && requested != watchPath_) StopWatching();
        struct Guard {
            bool& value;
            ~Guard() { value = false; }
        } guard{ loading_ };
        loading_ = true;
        ++attempts_;
        try {
            Modules next;
            Json data = next.Load(*resources_, requested, watching_);
            Install(data, &next);
            modules_ = std::move(next);
            stamps_ = ExpectedSnapshot(modules_);
            contentHash_ = CombineHash(modules_.digests);
            waiting_ = false;
            pendingSnapshot_.reset();
            retryAt_ = 0;
            error_.clear();
            ++applied_;
            revision_ = applied_;
            UpdateStatus();
            return true;
        } catch (const ResourceError& failure) {
            error_ = failure.detail;
        } catch (const Str& failure) {
            error_ = failure;
        } catch (const RuntimeFailure& failure) {
            error_ = failure.detail;
        } catch (const std::exception& failure) {
            error_ = Wide(failure.what());
        } catch (...) {
            error_ = L"Unexpected error while loading UI";
        }
        UpdateStatus();
        return false;
    }

    bool Watch(const Path& path, int intervalMs = 125) {
        if (loading_ || path.empty()) return false;
        StopWatching();
        if (!window_ || !window_->GetHwnd()) {
            error_ = L"Watch requires a live Window for its UI timer";
            UpdateStatus();
            return false;
        }
        const auto requested = Pin(path);
        if (!LoadFile(requested)) {
            if (!waitForResources_) return false;
            waiting_ = true;
        }
        watchPath_ = requested;
        watching_ = true;
        timer_ = window_->CreateTimer(0);
        if (!timer_) {
            error_ = L"Cannot create UI watcher timer";
            watching_ = false;
            UpdateStatus();
            return false;
        }
        timerConnection_ = timer_->Tick.connect([this]() { PollOnce(); });
        timer_->Start(intervalMs > 0 ? intervalMs : 125);
        if (!timer_->IsRunning()) {
            StopWatching();
            error_ = L"Cannot start UI watcher timer";
            UpdateStatus();
            return false;
        }
        UpdateStatus();
        return true;
    }

    void StopWatching() {
        if (timerConnection_) timerConnection_.disconnect();
        if (timer_) timer_->Stop();
        timer_.reset();
        watching_ = false;
        watchPath_.clear();
        waiting_ = false;
        pendingSnapshot_.reset();
        retryAt_ = 0;
        UpdateStatus();
    }

    bool PollOnce() {
        if (!watching_ || watchPath_.empty()) return false;
        if (loading_) return false;
        const ULONGLONG now = GetTickCount64();
        if (now < retryAt_) return false;
        ++pollCounter_;
        // Idle polls use stat signatures only. A content hash is refreshed
        // periodically and whenever a change is pending so same-mtime/same-size
        // edits are still detected without reading the whole UI tree 8x/second.
        const bool forceHash = pendingSnapshot_.has_value() || (pollCounter_ % 16 == 0);
        const auto current = waiting_ ? std::optional<Snapshot>(Snapshot{}) : CurrentSnapshot(modules_, forceHash);
        if (!current.has_value()) return false;
        if (!waiting_ && *current == stamps_ && error_.empty()) {
            pendingSnapshot_.reset();
            return false;
        }
        // A save often produces several rapid writes. Require two identical
        // timestamp+size+hash observations before rebuilding.
        if (!pendingSnapshot_.has_value() || *pendingSnapshot_ != *current) {
            pendingSnapshot_ = current;
            return false;
        }
        const Path path = watchPath_;
        if (!LoadFile(path)) {
            // Keep the last good tree and retry after a short cooldown while the
            // editor finishes or the user fixes the parse error.
            retryAt_ = now + 500;
            return false;
        }
        Reloaded.Fire();
        return true;
    }

    std::shared_ptr<UIElement> Find(const Str& id) const {
        auto it = controls_.find(id);
        return it == controls_.end() ? nullptr : it->second;
    }

    template<class T>
    std::shared_ptr<T> Native(const Str& id) const {
        return std::dynamic_pointer_cast<T>(Find(id));
    }

    std::shared_ptr<Layout> Root() const {
        if (mountHost_) return std::dynamic_pointer_cast<Layout>(mountHost_->GetContent());
        return window_ ? window_->GetRootLayout() : nullptr;
    }

    bool IsEmbedded() const noexcept { return mountHost_ != nullptr; }

    // Sizing is only meaningful for embedded hosts. The normal Window overload
    // keeps applying the document's window block as before.
    void SetEmbeddedViewport(float width, float height) {
        if (!mountHost_) return;
        embeddedViewport_ = Size(width, height);
        ApplyEmbeddedViewport();
    }

    void ApplyEmbeddedViewport() {
        if (!mountHost_ || !embeddedViewport_.has_value()) return;
        auto root = Root();
        if (!root) return;
        const float width = embeddedViewport_->width;
        const float height = embeddedViewport_->height;
        root->SetWidth(width);
        root->SetHeight(height);
        root->SetFillWidth(false);
        root->SetFillHeight(false);
        root->SetHorizontalStretchWeight(0.0f);
        root->SetVerticalStretchWeight(0.0f);
        mountHost_->SetContentAlignment(LayoutAlignment::Center, LayoutAlignment::Center);
        mountHost_->InvalidateLayout();
        root->InvalidateLayout();
        mountHost_->RequestRepaint();
    }

    const Str& LastError() const noexcept { return error_; }
    std::uint64_t Revision() const noexcept { return revision_; }
    std::uint64_t Applied() const noexcept { return applied_; }
    std::uint64_t Attempts() const noexcept { return attempts_; }
    const Str& ContentHash() const noexcept { return contentHash_; }
    const Path& EntryPath() const noexcept { return modules_.entry; }
    // Source identities and SHA-256 digests of the last committed document.
    const std::map<Str, Str>& ResourceDigests() const noexcept { return modules_.digests; }
    bool IsWatching() const noexcept { return watching_; }
    bool IsDegraded() const noexcept { return status_.degraded; }
    const std::vector<RuntimeDiagnostic>& Diagnostics() const noexcept { return diagnostics_; }
    const RuntimeStatus& Status() const noexcept { return status_; }

private:
    struct FileState {
        std::uint64_t mtime = 0;
        std::uint64_t size = 0;
        Str digest;
        bool operator==(const FileState&) const = default;
    };
    using Snapshot = std::map<Path, FileState>;

    Window* window_ = nullptr;
    LayoutHost* mountHost_ = nullptr;
    std::shared_ptr<ViewModel> model_;
    std::shared_ptr<ConnectionGroup> group_ = std::make_shared<ConnectionGroup>();
    std::vector<std::function<void()>> releases_;
    std::map<Str, Element> controls_;
    std::map<Str, NativeDefaults> defaults_;
    std::unique_ptr<Document> previous_;
    std::vector<RuntimeDiagnostic> diagnostics_;
    RuntimeStatus status_;
    Str error_;
    Str contentHash_;
    std::uint64_t revision_ = 0;
    std::uint64_t applied_ = 0;
    std::uint64_t attempts_ = 0;
    bool loading_ = false;

    std::shared_ptr<ResourceManager> resources_ = std::make_shared<ResourceManager>();
    bool waitForResources_ = false, waiting_ = false;
    Path Pin(const Path& path) const {
        if (path.empty()) return {};
        // Legacy disk-only callers may pass ./ui/main.json. Pin it once to
        // survive working-directory changes while the timer is running.
        if (path.is_absolute() || (!resources_->HasLocations() && !path.generic_wstring().starts_with(L"@"))) {
            std::error_code error;
            auto full = std::filesystem::absolute(path, error);
            if (!error) return full.lexically_normal();
        }
        return path.lexically_normal();
    }
    Modules modules_;
    Path watchPath_;
    Snapshot stamps_;
    std::optional<Snapshot> pendingSnapshot_;
    ULONGLONG retryAt_ = 0;
    std::uint64_t pollCounter_ = 0;
    std::optional<Size> embeddedViewport_;
    std::optional<Json> lastData_;
    struct Images {
        std::map<Str, std::shared_ptr<Image>> byId;
        std::shared_ptr<Image> Get(const Str& id) const {
            auto i = byId.find(id);
            return i == byId.end() ? nullptr : i->second;
        }
    };
    Images images_;
    Images PrepareImages(const Document& doc, Modules* files) {
        Images result;
        std::map<Str, std::shared_ptr<Image>> decoded;
        for (const auto& [id, node] : doc.nodes) {
            if (!node.builtin || !node.props.contains(L"src")) continue;
            const auto& source = node.props.at(L"src").StringValue();
            std::shared_ptr<Image> image;
            if (source.starts_with(L"data:image/")) {
                image = Image::FromBase64(WideToUtf8(source));
            } else {
                Require(files, L"Image src requires LoadFile/Watch or a data URI");
                const auto ext = Path(source).extension().wstring();
                Require(ext == L".png" || ext == L".jpg" || ext == L".jpeg" || ext == L".bmp" ||
                    ext == L".gif" || ext == L".tif" || ext == L".tiff", L"Unsupported image " + source);
                const auto file = files->Open(*resources_, source, ResourceKind::Image, files->origins.at(id));
                auto& cached = decoded[file.identity];
                const auto old = modules_.digests.find(file.identity);
                if (!cached && old != modules_.digests.end() && old->second == files->digests.at(file.identity) &&
                    modules_.imageSources.contains(id) && modules_.imageSources.at(id) == file.identity)
                    cached = images_.Get(id);
                if (!cached) cached = Image::FromMemory(file.bytes.data(), file.bytes.size());
                files->imageSources[id] = file.identity;
                image = cached;
            }
            Require(image && !image->IsNull() && image->Width() > 0 && image->Height() > 0,
                L"Cannot decode image on " + id);
            result.byId.emplace(id, std::move(image));
        }
        return result;
    }
    bool liveMutated_ = false;
    std::shared_ptr<Timer> timer_;
    Connection timerConnection_;
    bool watching_ = false;

    static bool IsContainer(UIElement& element) {
        return dynamic_cast<PageHost*>(&element) || dynamic_cast<ScrollViewer*>(&element) ||
            dynamic_cast<GridLayout*>(&element) || dynamic_cast<TabView*>(&element) ||
            dynamic_cast<NavigationView*>(&element) || dynamic_cast<Expander*>(&element) ||
            dynamic_cast<SplitView*>(&element) || dynamic_cast<Drawer*>(&element) ||
            dynamic_cast<LayoutHost*>(&element) || dynamic_cast<ColumnBox*>(&element) ||
            dynamic_cast<RowBox*>(&element);
    }

    static void ClearContainer(UIElement& element) {
        if (auto* pages = dynamic_cast<PageHost*>(&element)) pages->ClearPages();
        else if (auto* scroll = dynamic_cast<ScrollViewer*>(&element)) scroll->SetContent(nullptr);
        else if (auto* grid = dynamic_cast<GridLayout*>(&element)) grid->ClearChildren();
        else if (auto* tabs = dynamic_cast<TabView*>(&element)) tabs->ClearTabs();
        else if (auto* navigation = dynamic_cast<NavigationView*>(&element)) {
            while (navigation->PageCount() > 0) navigation->RemovePage(navigation->PageCount() - 1);
        }
        else if (auto* expander = dynamic_cast<Expander*>(&element)) expander->SetContent(nullptr);
        else if (auto* split = dynamic_cast<SplitView*>(&element)) { split->SetFirst(nullptr); split->SetSecond(nullptr); }
        else if (auto* drawer = dynamic_cast<Drawer*>(&element)) { drawer->SetContent(nullptr); drawer->SetPanel(nullptr); }
        else if (auto* host = dynamic_cast<LayoutHost*>(&element)) host->SetContent(nullptr);
        else if (auto* column = dynamic_cast<ColumnBox*>(&element)) column->ClearChildren();
        else if (auto* row = dynamic_cast<RowBox*>(&element)) row->ClearChildren();
    }

    static int IntProp(const NodeSpec& node, const wchar_t* key, int fallback) {
        const auto found = node.props.find(key);
        return found == node.props.end() ? fallback : static_cast<int>(found->second.number);
    }

    static bool BoolProp(const NodeSpec& node, const wchar_t* key, bool fallback) {
        const auto found = node.props.find(key);
        return found == node.props.end() ? fallback : found->second.number != 0.0f;
    }

    static std::vector<Str> ItemNames(const NodeSpec& node) {
        if (!node.items.empty()) return node.items;
        const auto found = node.props.find(L"items");
        if (found == node.props.end()) return {};
        Require(found->second.kind == Json::Array, L"Expected items array");
        std::vector<Str> names;
        names.reserve(found->second.items.size());
        for (const auto& item : found->second.items) names.push_back(item.StringValue());
        return names;
    }

    static Str ChildTitle(const NodeSpec& parent, const NodeSpec& child, std::size_t index,
        const wchar_t* fallbackPrefix) {
        const auto explicitTitle = child.props.find(L"tabTitle");
        if (explicitTitle != child.props.end()) return explicitTitle->second.StringValue();
        const auto names = ItemNames(parent);
        if (index < names.size()) return names[index];
        const auto text = child.props.find(L"text");
        if (text != child.props.end() && text->second.kind == Json::String && !text->second.text.empty())
            return text->second.text;
        return Str(fallbackPrefix) + std::to_wstring(index + 1);
    }

    static void AttachChild(UIElement& parent, const Element& child, const NodeSpec& parentNode,
        const NodeSpec& childNode, std::size_t index) {
        if (auto* pages = dynamic_cast<PageHost*>(&parent)) {
            auto page = std::dynamic_pointer_cast<Page>(child);
            Require(page != nullptr, L"PageHost requires Page children");
            pages->AddPage(page);
        } else if (auto* scroll = dynamic_cast<ScrollViewer*>(&parent)) {
            scroll->SetContent(child);
        } else if (auto* grid = dynamic_cast<GridLayout*>(&parent)) {
            const int columns = (std::max)(1, grid->GetColumnCount());
            const int row = IntProp(childNode, L"gridRow", static_cast<int>(index) / columns);
            const int col = IntProp(childNode, L"gridColumn", static_cast<int>(index) % columns);
            const int rowSpan = IntProp(childNode, L"gridRowSpan", 1);
            const int colSpan = IntProp(childNode, L"gridColumnSpan", 1);
            const auto h = static_cast<LayoutAlignment>(IntProp(childNode, L"gridHAlign", 3));
            const auto v = static_cast<LayoutAlignment>(IntProp(childNode, L"gridVAlign", 3));
            grid->AddChild(child, row, col, rowSpan, colSpan, h, v);
        } else if (auto* tabs = dynamic_cast<TabView*>(&parent)) {
            const Str title = ChildTitle(parentNode, childNode, index, L"Tab ");
            const bool closable = BoolProp(childNode, L"tabClosable", false);
            Require(tabs->AddTab(title, child, closable) >= 0, L"Cannot attach tab child to " + parentNode.type);
        } else if (auto* navigation = dynamic_cast<NavigationView*>(&parent)) {
            navigation->AddPage(ChildTitle(parentNode, childNode, index, L"Page "), child);
        } else if (auto* expander = dynamic_cast<Expander*>(&parent)) {
            expander->SetContent(child);
        } else if (auto* split = dynamic_cast<SplitView*>(&parent)) {
            if (index == 0) split->SetFirst(child);
            else if (index == 1) split->SetSecond(child);
            else throw RuntimeFailure(L"SplitView accepts at most two children");
        } else if (auto* drawer = dynamic_cast<Drawer*>(&parent)) {
            if (index == 0) drawer->SetContent(child);
            else if (index == 1) drawer->SetPanel(child);
            else throw RuntimeFailure(L"Drawer accepts at most two children");
        } else if (auto* host = dynamic_cast<LayoutHost*>(&parent)) {
            host->SetContent(child);
        } else if (auto* column = dynamic_cast<ColumnBox*>(&parent)) {
            column->AddChild(child);
        } else if (auto* row = dynamic_cast<RowBox*>(&parent)) {
            row->AddChild(child);
        } else {
            throw RuntimeFailure(L"Component does not accept children");
        }
    }

    static void PostAttach(UIElement& element, const NodeSpec& node) {
        if (auto* tabs = dynamic_cast<TabView*>(&element); tabs && !node.children.empty()) {
            const auto selected = node.props.find(L"selectedIndex");
            const int index = selected == node.props.end() ? 0 : static_cast<int>(selected->second.number);
            if (index >= 0 && index < tabs->GetTabCount()) tabs->SetSelectedIndex(index);
        } else if (auto* navigation = dynamic_cast<NavigationView*>(&element); navigation && !node.children.empty()) {
            const auto selected = node.props.find(L"selectedIndex");
            const int index = selected == node.props.end() ? 0 : static_cast<int>(selected->second.number);
            if (index >= 0 && index < static_cast<int>(navigation->PageCount())) navigation->Select(static_cast<std::size_t>(index));
        } else if (auto* pages = dynamic_cast<PageHost*>(&element)) {
            const auto selected = node.props.find(L"selectedIndex");
            if (selected != node.props.end()) {
                const int index = static_cast<int>(selected->second.number);
                if (index >= 0 && index < pages->GetPageCount()) pages->SetCurrentIndexInstant(index);
            }
        }
    }

    void DisconnectBindings() {
        for (auto it = releases_.rbegin(); it != releases_.rend(); ++it) {
            if (*it) (*it)();
        }
        releases_.clear();
        if (group_) group_->disconnectAll();
    }

    void RefreshCommandDiagnostics() {
        if (!previous_) return;
        diagnostics_.erase(std::remove_if(diagnostics_.begin(), diagnostics_.end(), [](const RuntimeDiagnostic& item) {
            return item.code == L"D_UNBOUND_COMMAND";
        }), diagnostics_.end());
        for (const auto& [id, node] : previous_->nodes) {
            auto check = [&](const Str& command) {
                if (!command.empty() && !model_->HasCommand(command))
                    Warn(diagnostics_, L"D_UNBOUND_COMMAND", id, L"Unregistered command " + command);
            };
            check(node.command);
            for (const auto& event : node.events) check(event.second);
        }
        UpdateStatus();
    }

    void ApplyWindow(const std::optional<Json>& previousWindow) {
        if (mountHost_) return;
        if (!previous_ || !previous_->window.has_value() || !window_) return;
        const auto& config = *previous_->window;
        auto changed = [&](const wchar_t* key) {
            const auto now = config.members.find(key);
            if (now == config.members.end()) return false;
            if (!previousWindow.has_value()) return true;
            const auto before = previousWindow->members.find(key);
            return before == previousWindow->members.end() || before->second != now->second;
        };
        if (changed(L"theme")) {
            if (config.At(L"theme").text == L"dark") window_->SetTheme(Theme::Dark());
            else window_->SetTheme(Theme::Light());
            window_->RequestThemeReapply();
        }
        if (changed(L"backdrop")) {
            const Str& mode = config.At(L"backdrop").text;
            window_->SetBackdrop(mode == L"acrylic" ? Backdrop::Acrylic :
                (mode == L"mica" ? Backdrop::Mica : Backdrop::None));
        }
        if (changed(L"title")) window_->SetTitle(config.At(L"title").text);
        if (changed(L"resizable")) window_->SetResizable(config.At(L"resizable").number != 0.0f);
        if (changed(L"background")) {
            window_->SetBackgroundColor(DecodeColor(config.At(L"background").text));
        }
        if ((changed(L"minWidth") || changed(L"minHeight")) &&
            config.members.contains(L"minWidth") && config.members.contains(L"minHeight")) {
            window_->SetMinSize(static_cast<int>(config.At(L"minWidth").number),
                static_cast<int>(config.At(L"minHeight").number));
        }
        if (window_->GetHwnd() && (changed(L"width") || changed(L"height")) &&
            config.members.contains(L"width") && config.members.contains(L"height")) {
            window_->SetSize(static_cast<int>(config.At(L"width").number),
                static_cast<int>(config.At(L"height").number));
        }
    }

    // Build and fully hydrate a detached shadow tree before the live tree or
    // its bindings are disturbed. Official property adapters and structured
    // hydration throw on malformed data (chart series mismatch, bad colours,
    // invalid date ranges, oversized matrices, ...). Running the same public
    // API sequence on shadow controls turns those failures into a prepare
    // phase: a rejected reload leaves the current document, native controls
    // and subscriptions untouched. Keyed instances are still patched in place
    // during the commit below, so control identity and user state are kept.
    static void ValidateShadow(const Document& doc, const Images& images,
        const std::shared_ptr<ViewModel>& model) {
        // Third-party factories/setters may have observable side effects. Their
        // safety net is the commit rollback below; the shadow pass is limited
        // to deterministic official builtins so a normal keyed reload never
        // invokes a custom factory an extra time.
        for (const auto& [id, node] : doc.nodes) {
            (void)id;
            if (!node.builtin) return;
        }
        std::map<Str, Element> shadow;
        for (const auto& [id, node] : doc.nodes) {
            auto instance = node.definition->Create();
            Require(instance != nullptr && !instance->GetParent() && !instance->GetWindow(),
                L"Factory must return a fresh detached element for " + id);
            instance->SetAutomationId(id);
            ConfigureInput(*instance, node, nullptr);
            ApplyProps(*instance, node);
            ApplyResource(*instance, node, images.Get(id));
            shadow.emplace(id, std::move(instance));
        }
        for (const auto& [id, node] : doc.nodes) {
            auto& parent = *shadow.at(id);
            for (std::size_t index = 0; index < node.children.size(); ++index) {
                const auto& childId = node.children[index];
                if (node.definition->attach) node.definition->attach(parent, shadow.at(childId), index);
                else AttachChild(parent, shadow.at(childId), node, doc.nodes.at(childId), index);
            }
            if (node.builtin) PostAttach(parent, node);
            parent.RefreshChildren();
        }
        Require(std::dynamic_pointer_cast<Layout>(shadow.at(doc.root)) != nullptr,
            L"Root must lower to an official Layout");
        auto group = std::make_shared<ConnectionGroup>();
        std::vector<std::function<void()>> releases;
        auto cleanup = [&]() {
            for (auto it = releases.rbegin(); it != releases.rend(); ++it) if (*it) (*it)();
            releases.clear();
            if (group) group->disconnectAll();
        };
        try {
            for (const auto& [id, node] : doc.nodes) {
                const auto& element = shadow.at(id);
                AttachBindings(element, node, *model, group, releases);
                AttachCommand(element, node, model, group);
                AttachEvents(element, node, model, group);
            }
        } catch (...) {
            cleanup();
            throw;
        }
        cleanup();
    }

    void CleanupFailedInstall() {
        DisconnectBindings();
        if (mountHost_) mountHost_->SetContent(nullptr);
        else if (window_) {
            auto currentRoot = window_->GetRootLayout();
            bool owned = false;
            for (const auto& [id, element] : controls_) {
                (void)id;
                if (element == currentRoot) { owned = true; break; }
            }
            if (owned) window_->SetRootLayout(std::make_shared<ColumnBox>());
        }
        if (previous_) {
            for (const auto& [id, node] : previous_->nodes) {
                if (node.definition->unmount && controls_.contains(id)) {
                    try { node.definition->unmount(*controls_.at(id)); } catch (...) {}
                }
            }
        }
        controls_.clear();
        defaults_.clear();
        previous_.reset();
        diagnostics_.clear();
    }

    void RollbackCommitted() {
        const Json oldData = *lastData_;
        CleanupFailedInstall();
        InstallImpl(oldData, nullptr, true);
        liveMutated_ = false;
    }

    void Install(const Json& data, Modules* files = nullptr) {
        liveMutated_ = false;
        try {
            InstallImpl(data, files, false);
        } catch (...) {
            const auto failure = std::current_exception();
            if (liveMutated_) {
                try {
                    if (previous_ && lastData_.has_value()) RollbackCommitted();
                    else CleanupFailedInstall();
                } catch (...) {
                    liveMutated_ = false;
                    CleanupFailedInstall();
                }
            }
            liveMutated_ = false;
            std::rethrow_exception(failure);
        }
    }

    void InstallImpl(const Json& data, Modules* files, bool rollback) {
        std::vector<RuntimeDiagnostic> warnings;
        Document doc(data, warnings);
        auto images = rollback ? images_ : PrepareImages(doc, files);
        std::map<Str, Element> next;
        std::map<Str, NativeDefaults> nextDefaults;

        // Resolve all factories before disturbing the live tree or its connections.
        std::set<const UIElement*> allocated;
        for (const auto& current : controls_) allocated.insert(current.second.get());
        for (const auto& [id, node] : doc.nodes) {
            auto check = [&](const Str& command) {
                if (!command.empty() && !model_->HasCommand(command))
                    Warn(warnings, L"D_UNBOUND_COMMAND", id, L"Unregistered command " + command);
            };
            check(node.command);
            for (const auto& event : node.events) check(event.second);
            const bool reuse = previous_ && controls_.contains(id) && previous_->nodes.contains(id) &&
                !NeedsFreshInstance(previous_->nodes.at(id), node);
            auto instance = reuse ? controls_.at(id) : node.definition->Create();
            if (!reuse) {
                Require(!instance->GetParent() && !instance->GetWindow() && allocated.insert(instance.get()).second,
                    L"Factory must return a fresh detached element for " + id);
            }
            next.emplace(id, std::move(instance));
        }
        ValidateShadow(doc, images, model_);
        if (files) {
            for (auto& [path, probe] : files->probes) probe.pending = {};
            const auto snapshot = CurrentSnapshot(*files, true);
            Require(snapshot && *snapshot == ExpectedSnapshot(*files), L"UI changed while reading " + files->entry.wstring());
        }
        liveMutated_ = true;
        DisconnectBindings();
        if (previous_) {
            for (const auto& [id, element] : controls_) {
                (void)id;
                if (auto panel = std::dynamic_pointer_cast<ResponsiveBox>(element)) panel->RestoreFonts();
            }
        }
        for (const auto& [id, node] : doc.nodes) {
            const auto& element = next.at(id);
            if (controls_.contains(id) && controls_.at(id) == element) {
                nextDefaults.emplace(id, defaults_.at(id));
                const auto& oldNode = previous_->nodes.at(id);
                Patch(*element, oldNode, node, nextDefaults.at(id));
                const auto oldSource = oldNode.props.find(L"src");
                const auto newSource = node.props.find(L"src");
                const bool sourceChanged = (oldSource == oldNode.props.end()) != (newSource == node.props.end()) ||
                    (oldSource != oldNode.props.end() && oldSource->second != newSource->second);
                if (newSource != node.props.end() && (sourceChanged || images.Get(id) != images_.Get(id))) {
                    ApplyResource(*element, node, images.Get(id));
                }
            } else {
                element->SetAutomationId(id);
                NativeDefaults capture(*element);
                ConfigureInput(*element, node, nullptr);
                ApplyProps(*element, node);
                ApplyResource(*element, node, images.Get(id));
                nextDefaults.emplace(id, std::move(capture));
            }
        }

        Element restoreFocus;
        if (window_ && window_->GetFocusedElement()) {
            for (const auto& [id, element] : next) {
                (void)id;
                if (element.get() == window_->GetFocusedElement()) {
                    restoreFocus = element;
                    break;
                }
            }
        }

        auto same = [&](const Str& id) {
            return controls_.contains(id) && next.contains(id) && controls_.at(id) == next.at(id);
        };
        auto keepEdges = [&](const Str& id) {
            if (!previous_ || !same(id) || !previous_->nodes.contains(id) || !doc.nodes.contains(id)) return false;
            const auto& oldParent = previous_->nodes.at(id);
            const auto& newParent = doc.nodes.at(id);
            const auto& oldChildren = oldParent.children;
            const auto& newChildren = newParent.children;
            if (oldChildren != newChildren) return false;
            auto propChanged = [](const NodeSpec& before, const NodeSpec& after, const wchar_t* key) {
                const auto a = before.props.find(key);
                const auto b = after.props.find(key);
                if ((a == before.props.end()) != (b == after.props.end())) return true;
                return a != before.props.end() && a->second != b->second;
            };
            if ((newParent.type == L"TabView" || newParent.type == L"RibbonBar" ||
                 newParent.type == L"NavigationView") && propChanged(oldParent, newParent, L"items")) {
                return false;
            }
            if (newParent.type == L"GridLayout") {
                // Automatic flow cells are placed from index / column count.
                // A column, row or gap edit changes their coordinates even
                // though child order is identical, so reattach the cells.
                for (const wchar_t* key : { L"columns", L"rows", L"gap", L"spacing", L"columnGap", L"rowGap" }) {
                    if (propChanged(oldParent, newParent, key)) return false;
                }
            }
            for (const auto& child : oldChildren) {
                if (!same(child)) return false;
                const auto& oldChild = previous_->nodes.at(child);
                const auto& newChild = doc.nodes.at(child);
                if (newParent.type == L"GridLayout") {
                    for (const wchar_t* key : { L"gridRow", L"gridColumn", L"gridRowSpan",
                            L"gridColumnSpan", L"gridHAlign", L"gridVAlign" }) {
                        if (propChanged(oldChild, newChild, key)) return false;
                    }
                }
                if ((newParent.type == L"TabView" || newParent.type == L"RibbonBar" ||
                     newParent.type == L"NavigationView") &&
                    (propChanged(oldChild, newChild, L"tabTitle") ||
                     propChanged(oldChild, newChild, L"tabClosable"))) {
                    return false;
                }
            }
            return true;
        };

        // If the previous root is reused below a fresh root, detach it from the
        // window before tree assembly. Otherwise native CanAdoptChild rejects
        // the still-mounted instance and the new edge silently never forms.
        if (window_ && !mountHost_ && previous_) {
            auto oldRoot = window_->GetRootLayout();
            auto newRoot = std::dynamic_pointer_cast<Layout>(next.at(doc.root));
            if (oldRoot && newRoot && oldRoot != newRoot) {
                bool oldRootReused = false;
                for (const auto& [id, element] : next) {
                    (void)id;
                    if (element == oldRoot) { oldRootReused = true; break; }
                }
                if (oldRootReused) window_->SetRootLayout(newRoot);
            }
        }

        std::map<Str, std::shared_ptr<Page>> currentPages;
        std::map<Str, int> currentTabSelection;
        std::map<Str, int> currentNavSelection;
        if (previous_) {
            for (const auto& [id, node] : previous_->nodes) {
                auto found = controls_.find(id);
                if (found == controls_.end() || !found->second) continue;
                auto& element = *found->second;
                if (auto pages = dynamic_cast<PageHost*>(&element)) {
                    if (!keepEdges(id)) currentPages[id] = pages->GetCurrentPage();
                }
                if (!keepEdges(id)) {
                    if (auto* tabs = dynamic_cast<TabView*>(&element)) currentTabSelection[id] = tabs->GetSelectedIndex();
                    else if (auto* navigation = dynamic_cast<NavigationView*>(&element))
                        currentNavSelection[id] = static_cast<int>(navigation->Selected());
                }
                if (!keepEdges(id)) {
                    if (node.definition->clear) node.definition->clear(element);
                    else if (node.builtin && IsContainer(element)) ClearContainer(element);
                }
            }
        }

        for (const auto& [id, node] : doc.nodes) {
            if (keepEdges(id)) continue;
            auto& parent = *next.at(id);
            if (node.builtin && !node.children.empty()) {
                if (auto* tabs = dynamic_cast<TabView*>(&parent)) tabs->ClearTabs();
                else if (auto* navigation = dynamic_cast<NavigationView*>(&parent)) {
                    while (navigation->PageCount() > 0) navigation->RemovePage(navigation->PageCount() - 1);
                }
            }
            for (std::size_t index = 0; index < node.children.size(); ++index) {
                const auto& childId = node.children[index];
                if (node.definition->attach) node.definition->attach(parent, next.at(childId), index);
                else AttachChild(parent, next.at(childId), node, doc.nodes.at(childId), index);
            }
            if (node.builtin) PostAttach(parent, node);
        }

        for (const auto& [id, page] : currentPages) {
            if (!page || !next.contains(id)) continue;
            auto pages = std::dynamic_pointer_cast<PageHost>(next.at(id));
            if (!pages) continue;
            for (int index = 0; index < pages->GetPageCount(); ++index) {
                if (pages->GetPage(index) == page) {
                    pages->SetCurrentIndexInstant(index);
                    break;
                }
            }
        }
        for (const auto& [id, selected] : currentTabSelection) {
            if (!doc.nodes.contains(id)) continue;
            const auto& node = doc.nodes.at(id);
            if (node.props.contains(L"selectedIndex") || node.bind.contains(L"selectedIndex")) continue;
            auto tabs = std::dynamic_pointer_cast<TabView>(next.at(id));
            if (tabs && selected >= 0 && selected < tabs->GetTabCount()) tabs->SetSelectedIndex(selected);
        }
        for (const auto& [id, selected] : currentNavSelection) {
            if (!doc.nodes.contains(id)) continue;
            const auto& node = doc.nodes.at(id);
            if (node.props.contains(L"selectedIndex") || node.bind.contains(L"selectedIndex")) continue;
            auto navigation = std::dynamic_pointer_cast<NavigationView>(next.at(id));
            if (navigation && selected >= 0 && selected < static_cast<int>(navigation->PageCount()))
                navigation->Select(static_cast<std::size_t>(selected));
        }

        for (const auto& [id, node] : doc.nodes) {
            auto& element = next.at(id);
            if (node.type == L"Responsive") {
                auto panel = std::dynamic_pointer_cast<ResponsiveBox>(element);
                Require(panel != nullptr, L"Responsive element allocation failed");
                panel->rules.clear();
                panel->rules[L""] = node.layout;
                for (const auto& child : node.children) panel->rules[child] = doc.nodes.at(child).responsive;
                panel->InvalidateRules();
            }
            element->RefreshChildren();
        }

        auto root = std::dynamic_pointer_cast<Layout>(next.at(doc.root));
        Require(root != nullptr, L"Root must lower to an official Layout");
        if (mountHost_) mountHost_->SetContent(root);
        else window_->SetRootLayout(root);
        ApplyEmbeddedViewport();

        for (const auto& [id, node] : doc.nodes) {
            const auto& element = next.at(id);
            AttachBindings(element, node, *model_, group_, releases_);
            AttachCommand(element, node, model_, group_);
            AttachEvents(element, node, model_, group_);
        }
        if (restoreFocus && !window_->GetFocusedElement() && restoreFocus->GetWindow() == window_) {
            window_->FocusElement(restoreFocus.get());
        }

        // Lifecycle callbacks observe a mounted tree and are never fired on keyed reuse.
        auto notify = [&](const Str& id, const std::function<void(UIElement&)>& hook, UIElement& target) {
            if (!hook) return;
            try { hook(target); }
            catch (...) { Warn(warnings, L"D_LIFECYCLE", id, L"Component lifecycle callback failed"); }
        };
        if (previous_) for (const auto& [id, old] : previous_->nodes)
            if (!same(id)) notify(id, old.definition->unmount, *controls_.at(id));
        for (const auto& [id, node] : doc.nodes)
            if (!same(id)) notify(id, node.definition->mount, *next.at(id));

        const std::optional<Json> previousWindow = previous_ ? previous_->window : std::nullopt;
        controls_ = std::move(next);
        defaults_ = std::move(nextDefaults);
        previous_ = std::make_unique<Document>(std::move(doc));
        diagnostics_ = std::move(warnings);
        previous_->diagnostics_ = &diagnostics_;
        ApplyWindow(previousWindow);
        lastData_ = data;
        images_ = std::move(images);
        liveMutated_ = false;
    }

    // A few official composite widgets expose append-only public hydration
    // APIs (RadioGroup/MenuBar/StatusBar) or snapshot-only canvas data
    // (DiagramCanvas). Reusing their native object would make a JSON edit to
    // their structured props invisible. Keyed identity remains stable for all
    // patchable controls; only these immutable data sets are rebuilt.
    static bool NeedsFreshInstance(const NodeSpec& old, const NodeSpec& node) {
        if (old.definition != node.definition) return true;
        for (const auto& [key, adapter] : node.definition->properties)
            if (!adapter.reset && old.props.contains(key) && !node.props.contains(key)) return true;
        if (!node.builtin) return false;
        const bool listChanged = old.props != node.props || old.items != node.items;
        if (node.type == L"RadioGroup" || node.type == L"MenuBar" ||
            node.type == L"StatusBar" || node.type == L"ToastStack") {
            return listChanged;
        }
        if (node.type == L"DiagramCanvas") {
            for (const auto& key : { L"nodes", L"links" }) {
                const auto before = old.props.find(key);
                const auto after = node.props.find(key);
                if ((before == old.props.end()) != (after == node.props.end())) return true;
                if (before != old.props.end() && before->second != after->second) return true;
            }
        }
        return false;
    }

    static Snapshot ExpectedSnapshot(const Modules& source) {
        Snapshot snapshot;
        snapshot[Path{}] = {source.generation, 0, {}};
        for (const auto& [path, probe] : source.probes) {
            const auto& stamp = probe.stamp;
            snapshot[path] = {stamp.time, stamp.size, stamp.exists ? source.fileDigests.at(path) : L"<missing>"};
        }
        return snapshot;
    }

    std::optional<Snapshot> CurrentSnapshot(const Modules& source, bool forceHash) const {
        Snapshot snapshot;
        snapshot[Path{}] = {resources_->Revision(), 0, {}};
        for (const auto& [path, probe] : source.probes) {
            try {
                if (IsUpdating(path)) return std::nullopt;
                const auto stamp = ResourceManager::Inspect(probe.root, path);
                if (!stamp.exists) {
                    snapshot[path] = {0, 0, L"<missing>"};
                    continue;
                }
                const bool cached = !forceHash && probe.stamp == stamp && source.fileDigests.contains(path);
                auto hash = cached ? source.fileDigests.at(path) :
                    Digest(ResourceManager::Read(path, stamp, probe.limit).bytes);
                snapshot[path] = {stamp.time, stamp.size, std::move(hash)};
            } catch (const ResourceError&) { snapshot[path] = {0, 0, L"<unreadable>"}; }
        }
        return snapshot;
    }

    static Str CombineHash(const std::map<Str, Str>& digests) {
        std::string aggregate;
        for (const auto& [identity, hash] : digests) {
            aggregate += WideToUtf8(identity);
            aggregate.push_back('|');
            aggregate += WideToUtf8(hash);
            aggregate.push_back(';');
        }
        return Digest(aggregate);
    }

    void UpdateStatus() {
        status_.revision = revision_;
        status_.applied = applied_;
        status_.attempts = attempts_;
        status_.nodes = controls_.size();
        status_.watching = watching_;
        status_.contentHash = contentHash_;
        status_.lastError = error_;
        status_.diagnostics = diagnostics_;
        status_.degraded = std::any_of(diagnostics_.begin(), diagnostics_.end(), [](const RuntimeDiagnostic& item) {
            return item.severity == RuntimeDiagnosticSeverity::Warning || item.severity == RuntimeDiagnosticSeverity::Error;
        });
    }
};

} // namespace runtime_detail

using runtime_detail::Runtime;
using DeclarativeRuntime = Runtime;

} // namespace ZufyUI::decl

namespace ZufyUI {
using DeclarativeView = ::ZufyUI::decl::Runtime;
} // namespace ZufyUI
