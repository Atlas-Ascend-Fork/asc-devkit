# 样例字段速查

按当前文件或字段名查阅。索引中的路径相对 `samples/`，样例内部路径相对 `samples/<id>/`。

## L0 选择样例族 · index.md 与 index/agent.json

| 字段 | 如何使用 |
| --- | --- |
| `schema` | 文件格式及版本。先确认正在读总索引、family 分片、样例元数据还是源码地图。 |
| `sample_count`、`profile_count` | 样例总数、各样例构建配置数之和。同名 profile 可出现在不同样例中。 |
| `families.<family>` | `family` 是样例族。`count` 是族内样例数，`page` 指向 Markdown 简表，`shard` 指向含完整候选字段的 JSON 分片。 |
| `routes` | `patterns` 按计算模式找样例，`graph` 查相似和对比关系，`apis` 查源码中出现的 API，`traversal` 查阅读顺序，`glossary` 指向本页。 |
| `fingerprint`、`source_fingerprint` | 前者标识索引清单，检索记录中的 `index_fingerprint` 取此值。后者汇总样例源文件与 `case_io.py` 哈希，卡片另用 `card_sha256` 追踪。 |

## L1 筛选候选 · index/families/<family>.json

| 字段 | 如何使用 |
| --- | --- |
| `family`、`samples[]` | 当前样例族及其候选列表。用 `id` 定位样例目录，`title`、`aliases` 用于匹配名称和别名。 |
| `description`、`best_for` | 前者概述算子功能，后者说明适合参考的场景。 |
| `patterns`、`tags` | 前者是 `patterns.md` 使用的受控计算模式，后者是补充检索标签。`apis.md` 命中仅说明某份源码包含该调用，具体 profile 需回查。 |
| `similar_to`、`contrast_with` | `graph.md` 中用于寻找相似实现或对比差异的样例 ID。是否等价需逐场景核对。 |
| `dtypes` | 已登记的数据类型。空列表表示未列出，支持范围需查 `tests/validate.py` 和具体 profile。 |
| `profiles` | 此处为配置数量。具体名称见 `build-spec.json` 的 `profiles[].profile`。 |
| `card`、`card_sha256` | `SAMPLE_CARD.md` 的路径和内容哈希。用后者记录实际参考的卡片版本。 |

## L2 判断适用性 · SAMPLE_CARD.md 与 sample.json

| 字段 | 如何使用 |
| --- | --- |
| `target.products`、`target.architecture` | 样例面向的产品和编译架构。结合任务设备与 SDK 核对。 |
| `limitations` | 已知限制，结合卡片中的适用条件、数据流、并行方式及验证说明决定是否深读。 |
| `retrieval` | `best_for`、`patterns`、`similar_to`、`contrast_with` 在此维护，生成分片时展开到候选记录。 |
| `retrieval.read_order` | 样例建议阅读的文件顺序。按当前问题选择文件。 |
| `retrieval.golden_entry` | `tests/golden.py` 中计算真值的函数或 `类名.方法名`。在 `tests/validate.py` 核对实际传参和比较方式。 |

## L3 定位源码 · outline.json

| 字段 | 如何使用 |
| --- | --- |
| `sample`、`fingerprint` | 样例 ID 和该地图所引用文件及 `sample.json` 的内容指纹。此处的指纹仅覆盖当前样例。 |
| `files.<路径>.role` | 文件职责，用于定位 CMake 配置、运行辅助头文件、纯 CPU 驱动/校验脚本、真值或合并后的 fixture 包。 |
| `files.<路径>.entries` | 函数名到定义行的映射（`tests/validate.py` 同时登记算子入口函数与 `main`）。 |
| `kernels.<profile>.path` | 选定配置的独立 `.asc` 源码路径，对应 `build-spec.json` 中的 `source`。 |
| `kernels.<profile>.entries[]` | `symbol` 是设备函数名，`line` 是定义行，`launch` 是 `<<<>>>` 启动语句行。行号从 1 开始。 |

## 核对构建与运行协议 · build-spec.json、CMakeLists.txt 与 sample_runner.h

每个 profile 对应一份独立 `kernels/<profile>.asc`，由 `CMakeLists.txt` 编译为可执行程序，在 `main()` 中通过 `asc_sample::SampleRunner` 装载参数并以 `<<<blocks, 0, stream>>>` 启动核函数。

| 字段 / 文件 | 如何使用 |
| --- | --- |
| `operator`、`architecture`、`profiles[]` | 算子名称、目标架构（如 `dav-3510`）和 profile 列表。 |
| `profiles[].profile`、`source`、`target` | profile 名称、`kernels/<profile>.asc` 源码路径和 CMake 可执行目标名。 |
| `CMakeLists.txt` | 通过 `find_package(ASC REQUIRED)` 与 `add_executable` 注册各 profile 目标，支持 `-DSAMPLE_PROFILES` 按需筛选与 `-DCMAKE_ASC_RUN_MODE=npu|sim`。 |
| `sample_runner.h` | `SampleRunner` 解析 `<case_dir>/case.txt`，通过 ACL 完成设备内存分配、H2D/D2H 搬运与流同步；参数槽位顺序与 `main()` 中的 `Load*` 调用一一对应。 |
| `../case_io.py`、`tests/validate.py`、`tests/fixtures.json` | 顶层 `case_io.py` 负责文件 I/O 组包与子进程拉起；`tests/validate.py` 包含精简纯 CPU Host 编排（tiling、workspace、多核串联、结构体打包）与精度校验；需要 AICPU 调度元数据的样例统一打包在 `tests/fixtures.json`。 |

## 命令行返回值 · cli.py

`schema_version` 和 `command` 标识返回格式及命令。先看 `ok`、`status`，失败时查 `error`，成功时读取 `data`。

| 操作 | `data` 中的字段 |
| --- | --- |
| `list` | `count` 是匹配总数，`items` 受 `--limit` 限制。每项的 `card` 是路径，`profiles` 是数量。 |
| `show` | `card` 是卡片正文。`--section profiles` 返回名称列表，完整结果的 `profiles` 包含构建记录。`--section limits` 返回 `limitations`，完整结果用 `limits`。 |
