#include "test_pch.h"
#include "test_harness.h"
#include "ZufyUIDeclarative.h"

#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
namespace zd = ZufyUI::decl;
using P = ResourcePolicy;
struct Folder {
    fs::path path = fs::absolute(fs::path("temp") /
        ("resources-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64())));
    Folder() { fs::create_directories(path); }
    ~Folder() { std::error_code ec; fs::remove_all(path, ec); }
    void Write(const fs::path& name, std::string_view text) const {
        fs::create_directories((path/name).parent_path());
        std::ofstream out(path/name, std::ios::binary);
        out.write(text.data(), text.size());
        CHECK(out.good());
    }
};
template<class F>
bool Fails(F fn) {
    try { fn(); } catch (const ResourceError&) { return true; }
    return false;
}
constexpr unsigned char kBytes[] = "package";
constexpr EmbeddedResource kTable[] = {{ L"a.json", kBytes, sizeof(kBytes)-1 }};
constexpr char kMain[] = R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"include":"page.json"}]}})";
constexpr char kPage[] = R"({"id":"msg","type":"Label","props":{"text":"memory"}})";
constexpr char kDisk[] = R"({"id":"msg","type":"Label","props":{"text":"disk"}})";
constexpr char kDoc[] = R"({"schema":"zufyui.ui.v1","root":{"id":"root","type":"ColumnBox","children":[{"id":"msg","type":"Label","props":{"text":"test"}}]}})";

void Sources() {
    Folder folder;
    folder.Write(L"a.json", "file");
    folder.Write(L"icons/图标.bin", "icon");
    ResourceManager rm;
    auto pack = rm.MountEmbedded(kTable);
    auto dir = rm.MountDirectory(folder.path);
    CHECK(rm.Open(L"a.json").bytes == "file");
    rm.SetPolicy(P::MountOrder);
    CHECK(rm.Open(L"a.json").bytes == "package");
    rm.SetPolicy(P::EmbeddedFirst);
    CHECK(rm.Open(L"a.json").bytes == "package");
    auto alias = rm.MountDirectory(L"@img", folder.path / L"icons");
    CHECK(rm.Open(L"@img/图标.bin").bytes == "icon");
    CHECK(Fails([&] { rm.Open(L"@missing/a.json"); }));
    rm.SetPolicy(P::EmbeddedOnly);
    CHECK(Fails([&] { rm.Open(L"@img/图标.bin"); }));
    rm.SetPolicy(L"@img/**", P::FileOnly);
    CHECK(rm.Open(L"@img/图标.bin").bytes == "icon");
    rm.SetPolicy(L"@img/图标.bin", P::EmbeddedOnly);
    CHECK(Fails([&] { rm.Open(L"@img/图标.bin"); }));
    rm.ClearPolicies();
    CHECK(rm.Unmount(alias));
    rm.PutText(L"a.json", L"你好");
    CHECK(rm.Open(L"a.json").bytes.size() == 6);
    CHECK(rm.Remove(L"a.json"));
    CHECK(rm.Open(L"a.json").bytes == "package");
    rm.SetPolicy(P::FileOnly);
    CHECK(rm.Open(L"a.json").bytes == "file");
    CHECK(rm.Unmount(dir));
    CHECK(Fails([&] { rm.Open(L"a.json"); }));
    CHECK(rm.Unmount(pack) && !rm.Unmount(pack));
    rm.SetPolicy(P::FileFirst);
    for (const auto* bad : {L"../a", L".", L"dir/../x", L"C:/x", L"a:b", L"\\host", L"/a", L"a//b",
             L"con.txt", L"dir/nul", L"LPT2", L"bad.", L"dir/.. /a", L"", L"dir/"})
        CHECK(Fails([&] { rm.Open(bad); }));
    CHECK(Fails([&] { rm.Open(std::wstring(L"a\0b", 3)); }));
    auto holder = std::make_shared<std::string>("owned");
    std::weak_ptr<std::string> observer = holder;
    rm.MountMemory(L"view", *holder, holder);
    auto pinned = rm.Open(L"view");
    holder.reset();
    rm.Remove(L"view");
    CHECK(!observer.expired() && pinned.bytes == "owned");
    pinned = {};
    CHECK(observer.expired());
    CHECK(Fails([&] { rm.MountMemory(L"view", "bad", {}); }));
    rm.SetResourceRoot(folder.path);
    rm.SetCacheBudget(8);
    folder.Write(L"b", "bbbb");
    folder.Write(L"c", "cccc");
    rm.Preload(L"a.json"); rm.Preload(L"b");
    auto keep = rm.Open(L"a.json");
    CHECK(rm.GetStats().hits == 1);
    rm.Preload(L"c");
    CHECK(rm.GetStats().cachedFiles == 2 && rm.GetStats().cachedBytes == 8);
    CHECK(rm.Open(L"a.json").bytes == "file" && rm.GetStats().hits == 2);
    rm.Evict(L"a.json");
    CHECK(rm.GetStats().cachedFiles == 1);
    rm.SetCacheBudget(0);
    CHECK(!rm.GetStats().cachedBytes && keep.bytes == "file");
    CHECK(Fails([&] { rm.Open(ResourceRequest{L"b"}, 3); }));
    rm.SetFileResolver([&](const ResourceRequest&) { rm.PutText(L"nested", "x"); return ResolveResult::Pass(); });
    CHECK(Fails([&] { rm.Open(L"b"); }));
    rm.SetFileResolver([](const ResourceRequest&) -> ResolveResult { throw 42; });
    CHECK(Fails([&] { rm.Open(L"b"); }));
}

void Mixed() {
    Folder disk;
    Window window;
    CHECK(window.Create(420, 320, L"Resource watch"));
    zd::Runtime ui(window);
    auto& rm = ui.Resources();
    rm.SetResourceRoot(disk.path);
    rm.PutText(L"main.json", kMain);
    rm.PutText(L"page.json", kPage);
    int reloads = 0, missing = 0;
    ui.Reloaded.connect([&] { ++reloads; });
    rm.OnResourceMissing([&](auto&) { ++missing; return ResolveResult::Pass(); });
    CHECK(ui.Watch(L"main.json", 60000));
    auto label = ui.Native<Label>(L"msg");
    CHECK(label && label->GetText() == L"memory");
    if (!label) return;
    const auto hash = ui.ContentHash();
    auto change = [&] { CHECK(!ui.PollOnce()); CHECK(ui.PollOnce()); };
    disk.Write(L"page.json", kDisk);
    change();
    CHECK(label->GetText() == L"disk" && ui.ContentHash() != hash && reloads == 1);
    disk.Write(L"page.json", "{broken");
    CHECK(!ui.PollOnce()); CHECK(!ui.PollOnce());
    CHECK(!ui.LastError().empty() && reloads == 1 && !missing);
    CHECK(ui.Native<Label>(L"msg") == label && label->GetText() == L"disk");
    fs::remove(disk.path / L"page.json");
    Sleep(525);
    change();
    CHECK(ui.LastError().empty() && label->GetText() == L"memory" && ui.ContentHash() == hash);
    rm.PutText(L"page.json", kDisk);
    change();
    CHECK(label->GetText() == L"disk");
    disk.Write(L"page.json", kPage);
    rm.SetPolicy(P::EmbeddedOnly);
    change();
    CHECK(label->GetText() == L"disk");
    rm.SetPolicy(P::FileFirst);
    change();
    CHECK(label->GetText() == L"memory");
    rm.SetPolicy(P::FileOnly);
    CHECK(!ui.LoadFile(L"main.json") && missing == 1);
    CHECK(label->GetText() == L"memory");
    ui.StopWatching();
    rm.SetPolicy(P::EmbeddedFirst);
    disk.Write(L"other/sub.json", kDisk);
    rm.Remove(L"page.json");
    bool context = false;
    rm.OnResourceMissing([&](const ResourceRequest& req) {
        context = req.kind == ResourceKind::Include && req.name == L"page.json" &&
            req.requester == L"main.json" && req.entry == L"main.json";
        return ResolveResult::File(disk.path / L"other/sub.json");
    });
    fs::remove(disk.path / L"page.json");
    CHECK(ui.LoadFile(L"main.json") && context && label->GetText() == L"disk");
    rm.OnResourceMissing({});
    rm.SetFileResolver([](const ResourceRequest& req) {
        return req.kind == ResourceKind::Include ? ResolveResult::Bytes(kPage) : ResolveResult::Pass();
    });
    CHECK(ui.LoadFile(L"main.json") && label->GetText() == L"memory");
    rm.SetFileResolver({});
    CHECK(!ui.LoadFile(L"main.json"));
    CHECK(ui.LastError().find(L"main.json") != std::wstring::npos && ui.LastError().find(L"page.json") != std::wstring::npos);
    ui.SetWaitForResources(true);
    CHECK(ui.Watch(L"late.json", 60000) && ui.IsWatching());
    CHECK(!ui.LastError().empty());
    rm.PutText(L"late.json", kDoc);
    change();
    CHECK(ui.LastError().empty() && label->GetText() == L"test");
    ui.StopWatching();
}

void LookupBoundaries() {
    Folder disk;
    Window window;
    zd::Runtime ui(window);
    auto& rm = ui.Resources();
    const auto main = disk.path / "main.json";
    disk.Write("main.json", kMain);
    disk.Write("page.json", kPage);
    disk.Write("alternate/main.json", kMain);
    disk.Write("alternate/page.json", kDisk);
    int callbacks = 0;
    rm.OnResourceMissing([&](auto&) { ++callbacks; return ResolveResult::Pass(); });
    CHECK(ui.LoadFile(fs::relative(main)) && !callbacks);
    CHECK(ui.EntryPath() == main);
    rm.MountDirectory(L"@app", disk.path / "alternate");
    rm.SetResourceRoot(disk.path);
    CHECK(ui.LoadFile(L"@app/main.json"));
    auto message = ui.Native<Label>(L"msg");
    CHECK(message && message->GetText() == L"disk");
    fs::remove(disk.path / "alternate/page.json");
    CHECK(!ui.LoadFile(L"@app/main.json") && callbacks == 1);
    CHECK(message && message->GetText() == L"disk");
    CHECK(ui.ResourceDigests().size() == 2);
    disk.Write("main.json.updating", "busy");
    CHECK(!ui.LoadFile(L"main.json") && ui.Native<Label>(L"msg") == message);
    fs::remove(disk.path / "main.json.updating");
    CHECK(ui.LoadFile(L"main.json") && message && message->GetText() == L"memory");
    rm.SetFileResolver([&](const ResourceRequest& req) {
        if (req.kind == ResourceKind::Include) {
            CHECK(!ui.LoadFile(L"main.json"));
            return ResolveResult::Fail(L"application policy");
        }
        return ResolveResult::Pass();
    });
    CHECK(!ui.LoadFile(L"main.json") && ui.LastError().find(L"application policy") != std::wstring::npos);
    rm.SetFileResolver({});
    rm.PutText(L"page.json", R"({"include":"other.json"})");
    rm.PutText(L"other.json", kDisk);
    rm.SetPolicy(P::EmbeddedFirst);
    CHECK(ui.LoadFile(L"main.json") && message && message->GetText() == L"disk");
    rm.PutText(L"other.json", R"({"include":"page.json"})");
    CHECK(!ui.LoadFile(L"main.json") && message && message->GetText() == L"disk");
    rm.Remove(L"page.json");
    fs::remove(disk.path / "page.json");
    disk.Write("more/page.json", kDisk);
    rm.AddSearchPath(disk.path / "more");
    CHECK(ui.LoadFile(L"main.json"));
    CHECK(ui.ResourceDigests().size() == 2 && ui.LastError().empty());
}

void Graph() {
    Folder dir;
    Window window;
    zd::Runtime ui(window);
    auto& rm = ui.Resources();
    rm.SetResourceRoot(dir.path);
    dir.Write("main.json", kMain);
    rm.PutText(L"page.json", kPage);
    CHECK(ui.LoadFile(L"main.json"));
    rm.PutText(L"main.json", R"({"schema":"zufyui.ui.v1","tokens":"theme.json","root":{"id":"root","type":"ColumnBox","children":[{"include":"nested/view.json"}]}})");
    rm.PutText(L"theme.json", R"({"pad":8})");
    rm.PutText(L"nested/view.json", R"({"id":"row","type":"RowBox","children":[{"component":"part.json","id":"cell"}]})");
    rm.PutText(L"nested/part.json", R"({"type":"Card","props":{"padding":{"$token":"pad"}},"children":[{"id":"title","type":"Label","props":{"text":"Nested"}}]})");
    rm.SetPolicy(P::EmbeddedOnly);
    CHECK(!ui.LoadFile(L"main.json"));
    rm.SetRelativeToRequester(true);
    CHECK(ui.LoadFile(L"main.json"));
    CHECK(ui.Native<Label>(L"cell.title") && ui.Native<Label>(L"cell.title")->GetText() == L"Nested");
    const auto prior = ui.Revision();
    rm.PutText(L"nested/view.json", R"({"id":"row","type":"RowBox","children":[{"include":"view.json"}]})");
    CHECK(!ui.LoadFile(L"main.json") && ui.Revision() == prior);
    CHECK(ui.LastError().find(L"circular") != std::wstring::npos);
    rm.PutText(L"nested/view.json", R"({"id":"row","type":"RowBox","children":[{"include":"../page.json"}]})");
    CHECK(!ui.LoadFile(L"main.json") && ui.Revision() == prior);
    rm.PutText(L"nested/view.json", "");
    CHECK(!ui.LoadFile(L"main.json") && ui.Revision() == prior);
    rm.PutText(L"nested/view.json", std::string(4*1024*1024+1, ' '));
    CHECK(!ui.LoadFile(L"main.json") && ui.Revision() == prior);
    rm.PutText(L"nested/view.json", R"({"id":"pic","type":"Label","props":{"src":"icon.png"}})");
    std::ifstream f("src/ZufyUIDeclarativeDemo/ui/assets/app-icon.png", std::ios::binary);
    rm.PutBytes(L"nested/icon.png", std::string(std::istreambuf_iterator<char>(f), {}));
    CHECK(ui.LoadFile(L"main.json"));
    auto pic = ui.Native<Label>(L"pic");
    CHECK(pic && pic->GetImage());
    auto image = pic ? pic->GetImage() : nullptr;
    rm.PutBytes(L"nested/icon.png", "bad");
    CHECK(!ui.LoadFile(L"main.json") && image && pic->GetImage() == image);
}

void Pages() {
    Window window;
    CHECK(window.Create(460, 300, L"Lazy pages"));
    auto host = std::make_shared<Card>();
    window.GetRootColumnBox()->AddChild(host);
    auto resources = std::make_shared<ResourceManager>();
    resources->SetPolicy(P::EmbeddedOnly);
    resources->PutText(L"A.json", kDoc);
    resources->PutText(L"B.json", kDoc);
    int lookups = 0, setups = 0;
    resources->SetFileResolver([&](auto&) { ++lookups; return ResolveResult::Pass(); });
    {
        zd::LazyPages pages(window, host, resources);
        CHECK(pages.Add(L"A", L"A.json"));
        CHECK(!pages.Add(L"A", L"other.json"));
        CHECK(pages.Add(L"B", L"B.json", zd::LazyPages::Retention::ReleaseOnLeave,
            [&](zd::Runtime&) { ++setups; CHECK(!pages.Navigate(L"A")); }, true));
        CHECK(pages.Add(L"C", L"C.json"));
        CHECK(pages.Add(L"D", L"A.json"));
        CHECK(!lookups && !setups && !pages.Current() && !pages.ResidentCount());
        CHECK(pages.Navigate(L"A"));
        CHECK(lookups == 1 && pages.Current());
        if (!pages.Current()) return;
        auto a = pages.Current()->Native<Label>(L"msg");
        CHECK(a && a->GetWindow() == &window);
        if (!a) return;
        a->SetText(L"saved");
        CHECK(!pages.Navigate(L"C") && !pages.LastError().empty());
        CHECK(pages.CurrentName() == L"A" && pages.Current()->Native<Label>(L"msg") == a);
        CHECK(!pages.Evict(L"A"));
        CHECK(pages.Navigate(L"B") && setups == 1 && pages.Current()->IsWatching());
        std::weak_ptr<Label> b = pages.Current()->Native<Label>(L"msg");
        CHECK(!b.expired() && pages.ResidentCount() == 2 && !a->GetWindow());
        CHECK(pages.Navigate(L"A"));
        CHECK(b.expired() && pages.Current()->Native<Label>(L"msg") == a);
        CHECK(a->GetText() == L"saved" && a->GetWindow() == &window);
        CHECK(pages.Navigate(L"B") && setups == 2);
        CHECK(pages.Navigate(L"D") && pages.ResidentCount() == 2);
        pages.SetCacheLimit(0);
        CHECK(pages.ResidentCount() == 1 && !pages.Evict(L"A"));
        CHECK(pages.Navigate(L"A") && pages.Current()->Native<Label>(L"msg") != a);
        CHECK(!pages.Navigate(L"none") && pages.CurrentName() == L"A");
    }
    CHECK(!host->GetContent());
}

void ResourcesTest() { Sources(); Mixed(); LookupBoundaries(); Graph(); Pages(); }
}
static const ztest::TestSuite suites[] = { { "resources", &ResourcesTest } };
int main(int argc, char** argv) {
    return ztest::RunSuites(argc, argv, suites, 1, "resources");
}
