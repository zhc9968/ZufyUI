# SettingsStore

ZufyUI 的 SettingsStore 是一个显式、header-only、C++20 的低耦合设置存储。它从社区版 Settings 中吸收了“可注入存储、备份回退、schema 迁移、布局快照”的方向，但重新实现了强类型值模型、确定性 JSON、严格解析和事务式加载；不依赖第三方 JSON 库，也不依赖窗口或主题系统的运行时状态。

公共入口：

- **src/include/ZufyUISettings.h**：聚合入口，包含真实实现。
- **src/include/ZufyUI/services/SettingsStore.h**：完整实现，包含标准库与 Windows 文件 API。
- **src/tests/modules/test_settings_store.cpp**：Release x64 定向回归测试。

两个头文件均为 UTF-8 带 BOM，可直接包含：

~~~cpp
#include "ZufyUISettings.h"

ZufyUI::FileSettingsBackend backend(L"config/app.json");
ZufyUI::SettingsStore settings(backend, /*schemaVersion=*/1);

if (!settings.Load()) {
    // 首次运行没有文件，或主/备份都不可用；是否使用默认值由应用决定。
    settings.SetString("appearance.theme", "system");
}

settings.SetInt("window.width", 1280);
settings.SetDouble("ui.scale", 1.25);
settings.SetBool("window.maximized", false);
settings.Save();
~~~

SettingsStore 构造后不会自动读盘，Set/Remove/Clear 不会自动写盘，窗口或主题辅助函数也不会自动修改应用。只有显式调用 Load/Save 或 CaptureLayout/RestoreLayout 才会访问对应数据。

## 类型化值与 API

值是封闭的标量集合：string、64 位有符号整数、double、bool。整数键不会按 double 读取，double 键也不会按整数读取；字符串不能冒充数字或布尔值。整数统一存为 std::int64_t，模板 Get<int> 仅在范围可容纳时返回结果。double 必须是有限值，NaN 和正负无穷会被拒绝。空键和非法 UTF-8 字符串也会被拒绝。

~~~cpp
settings.SetString("user.name", "Ada");
settings.SetInt("window.width", 1280);
settings.SetDouble("ui.scale", 1.25);
settings.SetBool("window.maximized", true);

auto name = settings.GetString("user.name");       // optional<string>
auto width = settings.GetInt("window.width");      // optional<int64_t>
auto scale = settings.GetDouble("ui.scale");       // optional<double>
auto zoom = settings.GetBool("window.maximized");  // optional<bool>

std::int64_t fallback = settings.GetInt("missing", 800);
auto typedWidth = settings.Get<int>("window.width");
auto same = settings.Get("ui.scale", 1.0);
~~~

Get<T>/Set 接受 string、整数、浮点、bool；跨数值类型读取不会隐式转换。GetString/GetInt/GetDouble/GetBool 与对应 Set 方法是最直接的稳定接口。

维护接口：

| API | 行为 |
|---|---|
| Remove(key) | 键存在时删除并返回 true；缺失时返回 false。 |
| Clear() | 返回实际删除的键数；非空时 revision 只增加一次。 |
| Keys() | 返回按 UTF-8 字节序升序排列的键快照。 |
| Contains / Size / Empty | 只读查询当前内存状态。 |
| Snapshot() | 只读 SettingsValues，用于批量读取或传给其他只读逻辑。 |
| Revision() | 当前实例的单调修改计数。 |
| SchemaVersion() | 当前实例写入和接受的目标 schema 版本。 |
| WasRecovered() | 最近一次成功 Load 是否来自备份。 |
| WasMigrated() | 最近一次成功 Load 是否执行了迁移回调。 |

revision 规则：

- 只有内存内容实际改变时才递增：新键、不同类型的写入、不同值、删除存在键、清除非空集合。
- 写入完全相同的类型和值不递增；键不存在时的 Remove、空集合 Clear、非法写入不递增。
- 成功的 Load 无论内容是否与旧内存相同都恰好递增一次，迁移作为同一次 Load 不额外递增。
- Save、失败或回滚的 Load/迁移、只读还原不递增 revision。
- revision 不是跨进程持久化字段，Save 不会把它写进 JSON。

SettingsStore 不可拷贝；实例不承诺线程安全。多线程保存同一实例或同一文件时，调用方需要自行串行化。

## 确定性 JSON

文件格式是严格的对象包装，版本与值分开：

~~~json
{
  "schemaVersion": 1,
  "values": {
    "app": "ZufyUI",
    "enabled": true,
    "ratio": 1.0,
    "width": 1280
  }
}
~~~

ExportJson() 不依赖 locale 或容器插入顺序：

- schemaVersion 总在最前；values 的键按 UTF-8 字节序排列。
- 两空格缩进、固定换行和冒号间距；空 values 输出 {}。
- 字符串只转义 JSON 必须转义的字符；控制字符使用 \b、\f、\n、\r、\t 或小写 \u00xx，其余合法 UTF-8 原样写出。
- 整数用十进制；double 使用 locale 无关的最短往返表示，并保证结果带小数点或指数，使 1.0 重载后仍是 double。
- 输入可带 UTF-8 BOM；输出不带 BOM，避免同一内容出现两种导出结果。

解析器拒绝重复键、未知根字段、缺少 schemaVersion/values、schemaVersion 非正整数、尾随内容、非法 UTF-8、孤立代理项、溢出数字以及 null/数组/对象等不支持的标量。单个文档读写上限为 16 MiB。

## 后端与原子写入

SettingsBackend 是完全可注入的纯虚接口：

~~~cpp
class SettingsBackend {
public:
    virtual std::optional<std::string> ReadPrimary() = 0;
    virtual std::optional<std::string> ReadBackup() = 0;
    virtual bool WritePrimary(std::string_view bytes) = 0;
    virtual bool WriteBackup(std::string_view bytes) = 0;
    virtual bool QuarantinePrimary(std::string_view bytes);
};
~~~

内置 MemorySettingsBackend 把主文件、备份和隔离副本保存在内存中，适合测试、预览配置或由应用同步到自定义介质。PrimaryJson/BackupJson/QuarantinedJson 可用于检查内容。它不提供持久化。

FileSettingsBackend(path) 使用三个同目录位置：

- path：主文件。
- path + .bak：上一份结构有效的主文件。
- path + .corrupt：最近一次被隔离的损坏主文件，由后端尽力保存。

所有文件写入都在目标同目录创建唯一临时文件，完整写入并调用 FlushFileBuffers，然后通过 MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) 原子替换目标。任意阶段失败都会删除临时文件，原目标保持不变。目录不存在时会尝试创建。

Save 的顺序：

1. 把当前内存编码为确定性 JSON。
2. 读取现有主文件。若它结构有效且写入者未处于“已从备份恢复、等待修复”状态，先把现有主文件原子写入 .bak；备份写失败会立即中止，不触碰主文件。
3. 原子写入主文件。失败时保留原主文件并返回 false，内存值与 revision 不变。
4. 成功后结束备份保护状态。Save 不要求先成功 Load，也不因写入相同内容而改变 revision。

因此首次 Save 只有主文件；第二次 Save 才有前一份 .bak。若保存到旧主文件时替换阶段失败，.bak 可能已经更新为刚读取的旧主文件，但主文件仍是完整的旧内容，临时文件不会残留。若主文件属于比当前实例更新的 schema，Save 会拒绝覆盖。

## 损坏隔离与回退

Load 的主路径如下：

1. 读取主文件并执行完整 JSON 校验。有效且版本等于目标版本时一次性提交到内存。
2. 主文件结构损坏时，先调用 QuarantinePrimary 保存坏字节，再尝试 .bak。坏文件被隔离失败不妨碍继续恢复。
3. 备份有效且版本可接受时提交备份内容，WasRecovered() 为 true，revision 递增一次。
4. 主文件缺失时也允许使用备份；两者都不存在或都损坏时返回 false。失败的 Load 不修改既有内存、revision 或恢复标记。

从备份恢复后，protectBackup 状态会阻止下一次 Save 把磁盘上仍损坏的主文件轮换进 .bak。于是 Save 会修复主文件，同时保留恢复所用的有效 .bak；成功写入主文件后解除保护，后续 Save 恢复正常轮换。

迁移失败、缺少迁移回调或主文件是未来版本时，Load 返回 false 且不会尝试旧备份。这是有意的防降级策略：语法损坏可以回退，无法解释的有效新数据不应被旧版本静默替换。

## schema 版本与迁移

构造函数的 schemaVersion 小于 1 时按 1 处理。Migration 签名为：

~~~cpp
using Migration = std::function<bool(
    std::int64_t fromVersion,
    std::int64_t toVersion,
    SettingsValues& values)>;
~~~

Load 读到较旧 schema 时调用一次回调，由调用方把 values 从 fromVersion 直接升级到 toVersion。回调可使用 SettingsValues::SetString/SetInt/SetDouble/SetBool/Remove/Get*。回调返回 true 后，整个候选集合才以当前 schemaVersion 一次性提交，WasMigrated() 为 true。返回 false 或抛出异常都视为失败，半修改的候选值不会进入 store，也不会回退到备份。

回调不会为每个中间版本自动循环；多步升级可在回调内部判断 fromVersion，或组合应用自己的迁移表。Load 成功后目标版本由实例的 SchemaVersion() 决定，下一次 Save 写出新的 schemaVersion。主文件已是目标版本时不调用回调。

## 可选布局快照

SettingsStore::LayoutState 只是普通数据，不持有 HWND、不调用 Win32 窗口 API、不调用 ThemeManager，也不切换页面：

~~~cpp
SettingsStore::LayoutState snapshot;
snapshot.window = SettingsStore::WindowPlacement{-120, 48, 1280, 800, true};
snapshot.theme = SettingsStore::LayoutTheme::Dark;
snapshot.selectedPage = 2;

settings.CaptureLayout(snapshot);

auto restored = settings.RestoreLayout();
if (restored && restored->window) {
    // 调用方自行校验显示器、DPI 与可见区域后再 SetWindowPlacement。
}
~~~

CaptureLayout 写入七个普通键：layout.window.x、layout.window.y、layout.window.width、layout.window.height、layout.window.maximized、layout.theme、layout.page。窗口宽高必须为正，页号必须非负，主题取 System/Light/Dark；非法快照整体拒绝。window、theme 或 selectedPage 缺失时会清除对应旧键。每个实际变化都按普通 Set/Remove 计入 revision。

RestoreLayout 只读当前设置并返回 optional<LayoutState>。它不修改 SettingsStore，也不修改应用。窗口五个键必须齐全且类型正确、宽高为正、坐标可表示为 int，否则仅忽略 window；未知主题或负页号同样只忽略该子项。页号 0 是合法值。调用方应自行处理多显示器裁剪、最小尺寸、DPI 和恢复时机。ZufyUI 的标题栏按钮、PageHost、ThemeManager 均不会被该辅助自动驱动。

## 验证与边界

定向测试 tests/modules/test_settings_store.cpp 使用真实字符串、UTF-8/表情、控制转义、内存往返、真实文件持久化与 Win32 文件占用触发替换阶段失败，验证：

- 类型严格性、模板访问、fallback、revision/remove/clear/keys。
- 确定性 JSON 逐字节输出、double 1.0 类型保持、代理对与控制字符解码。
- 首存/备份轮换、文件占用时原子替换失败且原主文件完整、无 .tmp 残留、释放后可重试。
- 主文件损坏后的 .corrupt 隔离、.bak 回退、修复保存不覆盖有效备份、双损坏明确失败。
- 备份写失败阻断主文件替换、主文件写失败保留旧主文件。
- schema 1 到 3 的迁移参数与结果、迁移拒绝/异常回滚、恢复与迁移同时发生、未来版本拒绝降级。
- 布局全量捕获恢复、非法输入整体拒绝、缺省清除、单项损坏隔离、页号 0，以及恢复不改 revision。

限制：文件后端由 Win32 API 实现，面向 ZufyUI 的 Windows 目标；非 Windows 平台可使用自定义 SettingsBackend。原子替换依赖目标与临时文件位于同一卷（本实现固定在目标同目录）。JSON 只支持一层标量 values，不支持 null、数组、嵌套对象或注释。SettingsStore 不负责加密、权限隔离、跨进程锁、变更通知或自动应用布局；这些策略由应用在低耦合边界之外自行组合。
