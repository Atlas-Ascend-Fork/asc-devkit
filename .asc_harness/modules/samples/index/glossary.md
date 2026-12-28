# 样例字段速查

按当前文件或字段名查阅。索引中的路径相对 `samples/`，样例内部路径相对 `samples/<id>/`。

## L0 选择样例族 · index.md 与 index/agent.json

| 字段 | 如何使用 |
| --- | --- |
| `schema` | 文件格式及版本（总索引 `capi-samples-agent-index/1`、分片 `capi-samples-agent-family/1`、元数据 `capi-sample/1`、地图 `capi-sample-outline/2`）。 |
| `sample_count`、`profile_count` | 样例总数、各样例构建配置数之和。单源码合并后默认每样例 1 个 profile，运行期变体列于 `variants`。 |
| `families.<family>` | 粗粒度算子族。`count` 是族内样例数，`page` 指向 Markdown 导览表，`shard` 指向含完整候选字段与 `card_sha256` 的 JSON 分片。 |
| `routes` | `patterns` 按受控计算模式找样例，`graph` 查相似/对比关系，`apis` 按分组 API/特性反查，`traversal` 查渐进遍历规则，`glossary` 指向本页。 |
| `fingerprint`、`source_fingerprint` | 前者标识索引清单，交接记录中的 `index_fingerprint` 取此值；后者汇总样例源文件与 `case_io.py` 哈希，卡片另用 `card_sha256` 追踪。 |

## L1 筛选候选 · index/families/<family>.json

| 字段 | 如何使用 |
| --- | --- |
| `family`、`description`、`samples[]` | 当前算子族说明及候选列表。优先读 `.json` 分片一次获取全部筛选维度与 `card_sha256`。 |
| `id`、`title`、`aliases` | 用 `id` 定位样例目录，`title`/`aliases` 用于已知名称与别名匹配。 |
| `best_for`、`patterns`、`tags` | `best_for` 说明适用参考场景；`patterns` 为 `patterns.md` 使用的受控计算模式；`tags` 为统一 `kebab-case` 补充标签。 |
| `dtypes` | 统一逻辑张量数据类型（如 `float8_e4m3fn`、`float4_e2m1fn`、`float8_e8m0fnu`、`bfloat16`、`int32`），区分于底层打包载体 `uint8`；具体支持组合与约束回查 `tests/validate.py`。 |
| `target`、`core_type`、`programming_models` | 目标产品/架构/CANN 版本（如 `dav-3510`、`>=9.3.0`）、执行核类型（`aic`/`aiv`/`mix-aic-aiv`/`aiv-simd-simt`/`simt`）与编程模型（`simd_c_api`/`cube_c_api`/`simt_api`/`aiv_comm`）。 |
| `profiles`、`variants` | `profiles` 为构建配置数，`variants` 为单份 Tiling 驱动源码覆盖的运行期变体列表。 |
| `similar_to`、`contrast_with` | `similar_to` 为双向对称的同类实现邻居；`contrast_with` 为易混但语义/架构不同的对照样例。 |
| `card`、`card_sha256` | `SAMPLE_CARD.md` 的路径和内容哈希，交接契约中用 `card_sha256` 绑定卡片版本。 |

## L2 判断适用性 · SAMPLE_CARD.md

| 字段 | 如何使用 |
| --- | --- |
| `## 何时使用 / 何时不要使用` | 快速判断当前样例的语义、布局与非目标边界是否满足任务需求；若均不满足在 L2 早停。 |
| `## 数据流与并行`、`## 限制与相似对比` | 核对核类型（AIC/AIV/MIX/SIMT）、分块/缓冲/对齐限制及与近邻样例的核心差异。 |

## L3 定位源码 · outline.json

| 字段 | 如何使用 |
| --- | --- |
| `sample`、`fingerprint` | 样例 ID 与该地图覆盖文件及 `sample.json` 的内容指纹。 |
| `files.<路径>.role`、`entries` | 文件职责与 Python 函数名到定义行的映射（`tests/validate.py` 同时登记算子入口函数与 `main`）。 |
| `kernels.<profile>.path`、`target`、`variants` | `.asc` 源码路径、CMake 可执行目标名及运行时覆盖变体列表。 |
| `kernels.<profile>.main_line`、`tiling_entries`、`vf_entries` | 直接定位 `.asc` 中的 `main()`、Host Tiling/规划函数与 `__simd_vf__`/`__simt_vf__` 向量核函数行号，无需全文件扫描。 |
| `kernels.<profile>.entries[]` | `symbol` 是 `__global__` 核函数名，`template_args`（可选，仅模板核启动存在）区分同名核函数的不同模板特化分支，`line` 是定义行，`launch` 是 `<<<>>>` 启动行（均从 1 开始）。 |

## L4 核对契约与构建协议 · sample.json、CMakeLists.txt、sample_runner.h 与 tests/*

| 字段 / 文件 | 如何使用 |
| --- | --- |
| `target`、`execution`、`limitations` | `sample.json` 中声明的目标产品/架构/最低 CANN 版本、核执行模型与编程模型、已知限制与非目标边界。 |
| `retrieval.read_order`、`golden_entry` | `sample.json` 中的建议阅读顺序（首位 `SAMPLE_CARD.md`，紧接 `outline.json`）及 `tests/golden.py` 入口函数名（多原语样例需回查 `tests/validate.py` 核对各原语真值调用）。 |
| `sample.json` (`build.profiles[]`) | 唯一构建事实源（原 `build-spec.json` 已合并至此），登记 `profile`、`source`、`target`、`variants`。 |
| `CMakeLists.txt` | 通过 `find_package(ASC REQUIRED)` 与 `add_executable` 注册目标，支持 `-DSAMPLE_PROFILES` 与 `-DCMAKE_ASC_RUN_MODE=npu|sim`。 |
| `sample_runner.h`、`../case_io.py` | `SampleRunner` 与顶层 `case_io.py` 组成纯 CPU 文件 I/O 组包与 ACL 搬运协议，参数槽位顺序与 `main()` 中的 `Load*` 一一对应。 |
| `tests/validate.py`、`tests/fixtures.json` | `tests/validate.py` 负责纯 CPU Host 编排、参数守卫与零 `assert` 精度校验；静态用例与调度元数据统一打包在 `tests/fixtures.json`。 |

## 命令行返回值 · cli.py

`schema_version` 和 `command` 标识返回格式及命令。先看 `ok`、`status`，失败查 `error`，成功读 `data`。

| 操作 | `data` 中的字段 |
| --- | --- |
| `list` | `count` 为匹配总数，`truncated` 指示是否因 `--limit` 截断，`items` 含 `id`、`family`、`core_type`、`patterns`、`variants`、`card`、`profiles`。 |
| `show` | `card` 为卡片正文；`--section profiles` 返回名称列表，完整结果的 `profiles` 为构建记录数组；`--section limits` 返回 `limitations`，完整结果用 `limits`。 |
