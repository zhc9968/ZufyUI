// ============================================================================
// src/tests/modules/test_settings_store.cpp -- SettingsStore 定向回归测试
// 覆盖类型安全、确定性 JSON、内存/文件往返、原子替换失败、损坏回退、
// schema 迁移、revision/keys 与纯数据布局捕获恢复。
// ============================================================================
#include "test_pch.h"
#include "test_harness.h"
#include "ZufyUISettings.h"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {

struct TempDirectory {
    std::filesystem::path path;

    TempDirectory() {
        static std::atomic<unsigned int> sequence{0};
        path = std::filesystem::current_path() / L"temp" / L"settings-store-tests" /
            (L"zufyui-settings-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(sequence.fetch_add(1)));
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
        ec.clear();
        std::filesystem::create_directories(path, ec);
        if (ec) throw std::runtime_error("cannot create settings test directory");
    }

    ~TempDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

std::optional<std::string> ReadRaw(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>());
}

bool WriteRaw(const std::filesystem::path& path, std::string_view bytes) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) return false;
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return output.good();
}

int CountTempFiles(const std::filesystem::path& directory) {
    int count = 0;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
        if (entry.path().extension() == L".tmp") ++count;
    }
    return count;
}

class FaultInjectingBackend final : public SettingsBackend {
public:
    std::optional<std::string> ReadPrimary() override { return memory.ReadPrimary(); }
    std::optional<std::string> ReadBackup() override { return memory.ReadBackup(); }

    bool WritePrimary(std::string_view bytes) override {
        if (failPrimary) return false;
        return memory.WritePrimary(bytes);
    }

    bool WriteBackup(std::string_view bytes) override {
        if (failBackup) return false;
        return memory.WriteBackup(bytes);
    }

    bool QuarantinePrimary(std::string_view bytes) override {
        return memory.QuarantinePrimary(bytes);
    }

    MemorySettingsBackend memory;
    bool failPrimary = false;
    bool failBackup = false;
};

void test_settings_typed_json_roundtrip() {
    std::printf("SettingsStore 类型安全 / 确定性 JSON / 内存往返\n");

    MemorySettingsBackend backend;
    SettingsStore store(backend, 3);
    CHECK(store.SchemaVersion() == 3);
    CHECK(store.Revision() == 0);
    CHECK(store.Empty());
    CHECK(store.Keys().empty());

    const std::string theme = "深色主题 😀";
    const std::string note = std::string("A\n\"B\"\\C") + '\x01';
    CHECK(store.SetString("app.theme", theme));
    CHECK(store.SetInt("counter", -42));
    CHECK(store.SetBool("enabled", true));
    CHECK(store.SetString("format.note", note));
    CHECK(store.SetDouble("ratio", 1.0));
    CHECK(store.SetDouble("scale", 1.25));
    CHECK(store.Revision() == 6);
    CHECK(store.Size() == 6);
    CHECK(!store.Empty());

    CHECK(store.GetString("app.theme") == std::optional<std::string>(theme));
    CHECK(store.GetInt("counter") == std::optional<std::int64_t>(-42));
    CHECK(store.GetBool("enabled") == std::optional<bool>(true));
    CHECK(store.GetString("format.note") == std::optional<std::string>(note));
    CHECK(store.GetDouble("ratio") == std::optional<double>(1.0));
    CHECK(store.GetDouble("scale") == std::optional<double>(1.25));

    // 类型严格：数值类型之间不偷偷转换。
    CHECK(!store.GetInt("app.theme"));
    CHECK(!store.GetDouble("counter"));
    CHECK(!store.GetInt("ratio"));
    CHECK(!store.GetBool("counter"));
    CHECK(store.Get<std::string>("app.theme") == std::optional<std::string>(theme));
    CHECK(store.Get<int>("counter") == std::optional<int>(-42));
    CHECK(!store.Get<int>("ratio"));
    CHECK(store.Get<double>("scale") == std::optional<double>(1.25));
    CHECK(store.Get<bool>("enabled") == std::optional<bool>(true));
    CHECK(store.GetInt("missing", 99) == 99);
    CHECK(store.GetString("missing", "fallback") == "fallback");
    CHECK(store.Get("missing", std::int64_t{7}) == 7);

    const std::vector<std::string> expectedKeys = {
        "app.theme", "counter", "enabled", "format.note", "ratio", "scale"};
    CHECK(store.Keys() == expectedKeys);

    const std::string expected = R"JSON({
  "schemaVersion": 3,
  "values": {
    "app.theme": "深色主题 😀",
    "counter": -42,
    "enabled": true,
    "format.note": "A\n\"B\"\\C\u0001",
    "ratio": 1.0,
    "scale": 1.25
  }
})JSON";
    CHECK(store.ExportJson() == expected);
    CHECK(store.ExportJson() == expected);

    // 相同值不增加 revision；无效键、非有限浮点和越界无符号数被拒绝。
    CHECK(store.SetString("app.theme", theme));
    CHECK(store.SetDouble("ratio", 1.0));
    CHECK(store.SetInt("counter", -42));
    CHECK(store.Revision() == 6);
    CHECK(!store.SetString("", "value"));
    CHECK(!store.SetInt("", 1));
    CHECK(!store.SetDouble("broken.nan", std::numeric_limits<double>::quiet_NaN()));
    CHECK(!store.SetDouble("broken.inf", std::numeric_limits<double>::infinity()));
    CHECK(!store.Set("broken.unsigned", (std::numeric_limits<unsigned long long>::max)()));
    CHECK(!store.SetString("broken.utf8", std::string("\xFF", 1)));
    CHECK(store.Revision() == 6);

    // 首次 Save 只建立主文件；第二次 Save 把上一份有效主文件轮换到备份。
    CHECK(store.Save());
    CHECK(backend.PrimaryJson() == std::optional<std::string>(expected));
    CHECK(!backend.BackupJson());
    CHECK(store.Revision() == 6);

    CHECK(store.SetBool("enabled", false));
    CHECK(store.Revision() == 7);
    CHECK(store.Save());
    CHECK(store.Revision() == 7);
    CHECK(backend.BackupJson() == std::optional<std::string>(expected));
    const std::string latest = store.ExportJson();
    CHECK(backend.PrimaryJson() == std::optional<std::string>(latest));
    CHECK(latest.find("\"enabled\": false") != std::string::npos);

    SettingsStore loaded(backend, 3);
    CHECK(loaded.Load());
    CHECK(loaded.Revision() == 1);
    CHECK(!loaded.WasRecovered());
    CHECK(!loaded.WasMigrated());
    CHECK(loaded.GetString("app.theme") == std::optional<std::string>(theme));
    CHECK(loaded.GetInt("counter") == std::optional<std::int64_t>(-42));
    CHECK(loaded.GetBool("enabled") == std::optional<bool>(false));
    CHECK(loaded.GetString("format.note") == std::optional<std::string>(note));
    CHECK(loaded.GetDouble("ratio") == std::optional<double>(1.0));
    CHECK(!loaded.GetInt("ratio"));
    CHECK(loaded.ExportJson() == latest);

    // 显式 JSON 转义（含 UTF-16 代理对与控制字符）解码后导出为规范形式。
    MemorySettingsBackend escapedBackend;
    CHECK(escapedBackend.WritePrimary(
        R"({"values":{"line":"A\u000aB","text":"\u4e3b\u9898 \ud83d\ude00"},"schemaVersion":1})"));
    SettingsStore escaped(escapedBackend, 1);
    CHECK(escaped.Load());
    CHECK(escaped.GetString("text") == std::optional<std::string>("主题 😀"));
    CHECK(escaped.GetString("line") == std::optional<std::string>("A\nB"));
    CHECK(escaped.ExportJson().find("\"text\": \"主题 😀\"") != std::string::npos);
    CHECK(escaped.ExportJson().find("\"line\": \"A\\nB\"") != std::string::npos);

    // 空文档与有内容文档的格式都稳定。
    MemorySettingsBackend emptyBackend;
    SettingsStore empty(emptyBackend, 9);
    CHECK(empty.ExportJson() == "{\n  \"schemaVersion\": 9,\n  \"values\": {}\n}");
}

void test_settings_revision_remove_clear() {
    std::printf("SettingsStore revision / remove / clear\n");

    MemorySettingsBackend backend;
    SettingsStore store(backend, 1);
    CHECK(!store.Remove("missing"));
    CHECK(store.Revision() == 0);
    CHECK(store.Clear() == 0);
    CHECK(store.Revision() == 0);

    CHECK(store.Set("alpha", "one"));
    CHECK(store.Set("beta", 2));
    CHECK(store.Set("gamma", true));
    CHECK(store.Revision() == 3);
    CHECK(store.Remove("beta"));
    CHECK(store.Revision() == 4);
    CHECK(!store.Remove("beta"));
    CHECK(store.Revision() == 4);
    CHECK(store.Size() == 2);
    CHECK(store.Keys() == std::vector<std::string>({"alpha", "gamma"}));
    CHECK(store.Clear() == 2);
    CHECK(store.Revision() == 5);
    CHECK(store.Empty());
    CHECK(store.Clear() == 0);
    CHECK(store.Revision() == 5);
}

void test_settings_file_atomic_failure_and_recovery() {
    std::printf("SettingsStore 文件原子写失败 / 损坏隔离 / 备份回退\n");

    TempDirectory directory;
    const std::filesystem::path path = directory.path / L"应用设置.json";
    FileSettingsBackend backend(path);
    SettingsStore writer(backend, 1);

    CHECK(writer.SetString("theme", "light"));
    CHECK(writer.SetInt("width", 800));
    CHECK(writer.Save());
    const std::string first = writer.ExportJson();
    CHECK(ReadRaw(backend.PrimaryPath()) == std::optional<std::string>(first));
    CHECK(!ReadRaw(backend.BackupPath()));

    CHECK(writer.SetInt("width", 1024));
    CHECK(writer.Save());
    const std::string second = writer.ExportJson();
    CHECK(ReadRaw(backend.PrimaryPath()) == std::optional<std::string>(second));
    CHECK(ReadRaw(backend.BackupPath()) == std::optional<std::string>(first));

    // 共享读写但不共享删除的句柄允许读取和轮换备份，却阻止 MoveFileExW
    // 替换主文件：真实触发原子替换阶段失败。
    HANDLE held = CreateFileW(backend.PrimaryPath().c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(held != INVALID_HANDLE_VALUE);

    CHECK(writer.SetString("theme", "dark"));
    const std::uint64_t changedRevision = writer.Revision();
    const std::string third = writer.ExportJson();
    CHECK(!writer.Save());
    CHECK(writer.Revision() == changedRevision);
    CHECK(writer.GetString("theme") == std::optional<std::string>("dark"));
    CHECK(ReadRaw(backend.PrimaryPath()) == std::optional<std::string>(second));
    CHECK(ReadRaw(backend.BackupPath()) == std::optional<std::string>(second));
    CHECK(CountTempFiles(directory.path) == 0);
    CHECK(!std::filesystem::exists(backend.QuarantinePath()));
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);

    // 释放占用后同一内存状态可重试；主文件保持完整，备份仍是替换前版本。
    CHECK(writer.Save());
    CHECK(ReadRaw(backend.PrimaryPath()) == std::optional<std::string>(third));
    CHECK(ReadRaw(backend.BackupPath()) == std::optional<std::string>(second));
    CHECK(CountTempFiles(directory.path) == 0);
    CHECK(writer.Revision() == changedRevision);

    // 破坏主文件：新实例必须隔离原始坏字节并从 .bak 恢复。
    const std::string corrupt = "{ \"schemaVersion\": 1, broken";
    CHECK(WriteRaw(backend.PrimaryPath(), corrupt));
    SettingsStore reader(backend, 1);
    CHECK(reader.Load());
    CHECK(reader.WasRecovered());
    CHECK(!reader.WasMigrated());
    CHECK(reader.Revision() == 1);
    CHECK(reader.GetString("theme") == std::optional<std::string>("light"));
    CHECK(reader.GetInt("width") == std::optional<std::int64_t>(1024));
    CHECK(ReadRaw(backend.QuarantinePath()) == std::optional<std::string>(corrupt));

    // 恢复后的首次保存修复主文件，但不得用坏主文件覆盖原本有效的 .bak。
    const std::string protectedBackup = *ReadRaw(backend.BackupPath());
    CHECK(reader.SetInt("width", 1440));
    CHECK(reader.Save());
    CHECK(ReadRaw(backend.PrimaryPath()) == std::optional<std::string>(reader.ExportJson()));
    CHECK(ReadRaw(backend.BackupPath()) == std::optional<std::string>(protectedBackup));
    CHECK(ReadRaw(backend.QuarantinePath()) == std::optional<std::string>(corrupt));
    CHECK(CountTempFiles(directory.path) == 0);

    SettingsStore repaired(backend, 1);
    CHECK(repaired.Load());
    CHECK(!repaired.WasRecovered());
    CHECK(repaired.GetString("theme") == std::optional<std::string>("light"));
    CHECK(repaired.GetInt("width") == std::optional<std::int64_t>(1440));

    // 主文件与备份都损坏时明确失败，内存保持为空且不伪造恢复成功。
    const std::string corruptPrimary = "not json at all";
    const std::string corruptBackup = "[1,2,3]";
    CHECK(WriteRaw(backend.PrimaryPath(), corruptPrimary));
    CHECK(WriteRaw(backend.BackupPath(), corruptBackup));
    SettingsStore unrecoverable(backend, 1);
    CHECK(!unrecoverable.Load());
    CHECK(unrecoverable.Empty());
    CHECK(unrecoverable.Revision() == 0);
    CHECK(!unrecoverable.WasRecovered());
    CHECK(ReadRaw(backend.QuarantinePath()) == std::optional<std::string>(corruptPrimary));

    // 后端写备份失败必须发生在主文件被替换之前。
    FaultInjectingBackend faulty;
    SettingsStore guarded(faulty, 1);
    CHECK(guarded.SetString("value", "old"));
    CHECK(guarded.Save());
    const std::string oldPrimary = *faulty.memory.PrimaryJson();
    CHECK(guarded.SetString("value", "new"));
    faulty.failBackup = true;
    CHECK(!guarded.Save());
    CHECK(faulty.memory.PrimaryJson() == std::optional<std::string>(oldPrimary));
    faulty.failBackup = false;
    faulty.failPrimary = true;
    CHECK(!guarded.Save());
    CHECK(faulty.memory.PrimaryJson() == std::optional<std::string>(oldPrimary));
    faulty.failPrimary = false;
    CHECK(guarded.Save());
    CHECK(faulty.memory.PrimaryJson() == std::optional<std::string>(guarded.ExportJson()));
    CHECK(faulty.memory.BackupJson() == std::optional<std::string>(oldPrimary));
}

void test_settings_migration() {
    std::printf("SettingsStore schema version 迁移与拒绝策略\n");

    const std::string oldDocument = R"({
  "schemaVersion": 1,
  "values": {
    "legacy": true,
    "user": "Ada",
    "windowWidth": 900
  }
})";

    MemorySettingsBackend backend;
    CHECK(backend.WritePrimary(oldDocument));
    int invocations = 0;
    std::int64_t observedFrom = 0;
    std::int64_t observedTo = 0;
    SettingsStore store(backend, 3,
        [&](std::int64_t from, std::int64_t to, SettingsValues& values) {
            ++invocations;
            observedFrom = from;
            observedTo = to;
            if (from != 1 || to != 3) return false;
            const auto width = values.GetInt("windowWidth");
            const auto user = values.GetString("user");
            if (!width || !user) return false;
            if (!values.SetInt("window.width", *width)) return false;
            if (!values.SetString("user", *user + " Lovelace")) return false;
            values.Remove("windowWidth");
            values.Remove("legacy");
            return true;
        });

    CHECK(store.Load());
    CHECK(invocations == 1);
    CHECK(observedFrom == 1);
    CHECK(observedTo == 3);
    CHECK(store.WasMigrated());
    CHECK(!store.WasRecovered());
    CHECK(store.Revision() == 1);
    CHECK(!store.Contains("windowWidth"));
    CHECK(!store.Contains("legacy"));
    CHECK(store.GetInt("window.width") == std::optional<std::int64_t>(900));
    CHECK(store.GetString("user") == std::optional<std::string>("Ada Lovelace"));

    CHECK(store.Save());
    CHECK(backend.BackupJson() == std::optional<std::string>(oldDocument));
    CHECK(backend.PrimaryJson()->find("\"schemaVersion\": 3") != std::string::npos);

    int redundantCalls = 0;
    SettingsStore latest(backend, 3,
        [&](std::int64_t, std::int64_t, SettingsValues&) {
            ++redundantCalls;
            return true;
        });
    CHECK(latest.Load());
    CHECK(redundantCalls == 0);
    CHECK(!latest.WasMigrated());
    CHECK(latest.GetInt("window.width") == std::optional<std::int64_t>(900));
    CHECK(latest.GetString("user") == std::optional<std::string>("Ada Lovelace"));

    // 回调返回 false 或抛出异常都不得提交半迁移状态。
    MemorySettingsBackend refusedBackend;
    CHECK(refusedBackend.WritePrimary(oldDocument));
    SettingsStore refused(refusedBackend, 3,
        [](std::int64_t, std::int64_t, SettingsValues& values) {
            values.SetString("partial", "must-not-commit");
            return false;
        });
    CHECK(!refused.Load());
    CHECK(refused.Empty());
    CHECK(refused.Revision() == 0);
    CHECK(!refused.WasMigrated());

    SettingsStore throwing(refusedBackend, 3,
        [](std::int64_t, std::int64_t, SettingsValues& values) -> bool {
            values.SetString("partial", "must-not-commit");
            throw std::runtime_error("migration failed");
        });
    CHECK(!throwing.Load());
    CHECK(throwing.Empty());
    CHECK(throwing.Revision() == 0);
    CHECK(!throwing.WasMigrated());

    SettingsStore noMigration(refusedBackend, 3);
    CHECK(!noMigration.Load());
    CHECK(noMigration.Empty());

    // 主文件损坏、备份是旧 schema：回退与迁移可以同时发生。
    MemorySettingsBackend combined;
    const std::string broken = "{broken";
    CHECK(combined.WritePrimary(broken));
    CHECK(combined.WriteBackup(oldDocument));
    int combinedCalls = 0;
    SettingsStore recovered(combined, 2,
        [&](std::int64_t from, std::int64_t to, SettingsValues& values) {
            ++combinedCalls;
            if (from != 1 || to != 2) return false;
            const auto width = values.GetInt("windowWidth");
            if (!width || !values.SetInt("window.width", *width)) return false;
            values.Remove("windowWidth");
            return true;
        });
    CHECK(recovered.Load());
    CHECK(recovered.WasRecovered());
    CHECK(recovered.WasMigrated());
    CHECK(combinedCalls == 1);
    CHECK(combined.QuarantinedJson() == std::optional<std::string>(broken));
    CHECK(recovered.GetInt("window.width") == std::optional<std::int64_t>(900));

    // 主文件是未来版本时拒绝降级，即使备份恰好是当前版本也不能回退。
    MemorySettingsBackend future;
    CHECK(future.WritePrimary(R"({"schemaVersion":4,"values":{"value":1}})"));
    CHECK(future.WriteBackup(R"({"schemaVersion":3,"values":{"value":2}})"));
    int futureMigrations = 0;
    SettingsStore guarded(future, 3,
        [&](std::int64_t, std::int64_t, SettingsValues&) {
            ++futureMigrations;
            return true;
        });
    CHECK(!guarded.Load());
    CHECK(futureMigrations == 0);
    CHECK(guarded.Empty());
    CHECK(!guarded.WasRecovered());
    CHECK(guarded.Revision() == 0);

    // 重复键、未知根字段、非有限数与错误标量结构均按损坏处理。
    for (const std::string& invalid : {
             std::string(R"({"schemaVersion":1,"values":{"x":1,"x":2}})"),
             std::string(R"({"schemaVersion":1,"values":{},"extra":true})"),
             std::string(R"({"schemaVersion":1,"values":{"x":1e999}})"),
             std::string(R"({"schemaVersion":1,"values":{"x":null}})"),
             std::string(R"({"schemaVersion":0,"values":{}})")}) {
        MemorySettingsBackend bad;
        CHECK(bad.WritePrimary(invalid));
        SettingsStore rejected(bad, 1);
        CHECK(!rejected.Load());
        CHECK(rejected.Empty());
    }
}

void test_settings_layout_capture_restore() {
    std::printf("SettingsStore 窗口 / 主题 / 选中页纯数据捕获恢复\n");

    MemorySettingsBackend backend;
    SettingsStore store(backend, 1);
    SettingsStore::LayoutState captured;
    captured.window = SettingsStore::WindowPlacement{-120, 48, 1280, 800, true};
    captured.theme = SettingsStore::LayoutTheme::Dark;
    captured.selectedPage = 2;

    CHECK(store.CaptureLayout(captured));
    CHECK(store.Revision() == 7);
    CHECK(store.GetInt("layout.window.x") == std::optional<std::int64_t>(-120));
    CHECK(store.GetInt("layout.window.y") == std::optional<std::int64_t>(48));
    CHECK(store.GetInt("layout.window.width") == std::optional<std::int64_t>(1280));
    CHECK(store.GetInt("layout.window.height") == std::optional<std::int64_t>(800));
    CHECK(store.GetBool("layout.window.maximized") == std::optional<bool>(true));
    CHECK(store.GetString("layout.theme") == std::optional<std::string>("dark"));
    CHECK(store.GetInt("layout.page") == std::optional<std::int64_t>(2));

    const std::uint64_t beforeRestore = store.Revision();
    const auto restored = store.RestoreLayout();
    CHECK(restored.has_value());
    CHECK(restored == std::optional<SettingsStore::LayoutState>(captured));
    CHECK(store.Revision() == beforeRestore);

    // 非法输入整体拒绝，不产生部分写入。
    const std::uint64_t beforeInvalid = store.Revision();
    SettingsStore::LayoutState invalid;
    invalid.window = SettingsStore::WindowPlacement{0, 0, 0, 600, false};
    invalid.theme = SettingsStore::LayoutTheme::Light;
    CHECK(!store.CaptureLayout(invalid));
    invalid.window->width = 800;
    invalid.selectedPage = -1;
    CHECK(!store.CaptureLayout(invalid));
    invalid.selectedPage = 0;
    invalid.theme = static_cast<SettingsStore::LayoutTheme>(99);
    CHECK(!store.CaptureLayout(invalid));
    CHECK(store.Revision() == beforeInvalid);
    CHECK(store.RestoreLayout() == std::optional<SettingsStore::LayoutState>(captured));

    // 缺省项清除旧键；页号 0 是合法显式值。
    SettingsStore::LayoutState pageZero;
    pageZero.theme = SettingsStore::LayoutTheme::Light;
    pageZero.selectedPage = 0;
    CHECK(store.CaptureLayout(pageZero));
    CHECK(!store.Contains("layout.window.x"));
    CHECK(!store.Contains("layout.window.width"));
    CHECK(store.GetString("layout.theme") == std::optional<std::string>("light"));
    CHECK(store.GetInt("layout.page") == std::optional<std::int64_t>(0));
    const auto partial = store.RestoreLayout();
    CHECK(partial.has_value());
    CHECK(!partial->window.has_value());
    CHECK(partial->theme == std::optional<SettingsStore::LayoutTheme>(
        SettingsStore::LayoutTheme::Light));
    CHECK(partial->selectedPage == std::optional<int>(0));

    // 持久化后由全新的常量实例恢复，仍只返回数据。
    CHECK(store.Save());
    SettingsStore loaded(backend, 1);
    CHECK(loaded.Load());
    const std::optional<SettingsStore::LayoutState> dataOnly = loaded.RestoreLayout();
    CHECK(dataOnly == partial);

    // 单项类型/范围损坏只忽略该子项；其余有效字段仍可恢复。
    CHECK(loaded.SetString("layout.theme", "neon"));
    CHECK(loaded.SetInt("layout.window.x", 10));
    CHECK(loaded.SetInt("layout.window.y", 20));
    CHECK(loaded.SetInt("layout.window.width", 0));
    CHECK(loaded.SetInt("layout.window.height", 600));
    CHECK(loaded.SetBool("layout.window.maximized", false));
    CHECK(loaded.SetInt("layout.page", -3));
    CHECK(!loaded.RestoreLayout().has_value());
    CHECK(loaded.SetInt("layout.page", 4));
    const std::uint64_t corruptRevision = loaded.Revision();
    const auto salvaged = loaded.RestoreLayout();
    CHECK(salvaged.has_value());
    CHECK(!salvaged->window.has_value());
    CHECK(!salvaged->theme.has_value());
    CHECK(salvaged->selectedPage == std::optional<int>(4));
    CHECK(loaded.Revision() == corruptRevision);

    SettingsStore::LayoutState cleared;
    CHECK(loaded.CaptureLayout(cleared));
    CHECK(!loaded.RestoreLayout().has_value());
    CHECK(!loaded.Contains("layout.theme"));
    CHECK(!loaded.Contains("layout.page"));
}

} // namespace

int main(int argc, char** argv) {
    static const ztest::TestSuite suites[] = {
        {"settings-typed-json", test_settings_typed_json_roundtrip},
        {"settings-revision", test_settings_revision_remove_clear},
        {"settings-atomic-recovery", test_settings_file_atomic_failure_and_recovery},
        {"settings-migration", test_settings_migration},
        {"settings-layout-capture", test_settings_layout_capture_restore},
    };
    return ztest::RunSuites(argc, argv, suites,
        sizeof(suites) / sizeof(suites[0]), "settings-store");
}
