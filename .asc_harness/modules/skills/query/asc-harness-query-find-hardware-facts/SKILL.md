---
name: asc-harness-query-find-hardware-facts
description: 查询昇腾 NPU 各架构的硬件事实并给出出处：芯片规格分档与 SoC 版本号对应的核数和内存、存储容量与对齐要求、数据通路、指令队列深度、各执行单元支持的数据类型与相对算力、硬件约束、特性支持、架构迁移变更。规划 Buffer 和多核切分、选择搬运接口、做跨架构迁移，或需要给出硬件参数依据时使用。
---

# 昇腾 NPU 硬件事实查询

需要工作区时，使用用户为本次任务指定的绝对路径 `$ASC_WORKSPACE`。路径未明确时先询问用户。

筛选优化方案时，分别核对每个目标 SoC 的容量、对齐与执行单元能力，区分规格适用范围和实测范围。未知型号保留缺项。

这个 Skill 通过内置脚本只读查询本地硬件事实数据库。数据库收录昇腾 NPU 五个架构的规格分档、规格、通路、约束、数据类型支持、特性和架构变更，每条事实都带来源文档、行号和原文摘录。回答硬件参数时先查库，不要凭记忆给数字。

所有查询都走 Skill 目录下的 `scripts/hardware_query.py`（在工作区中位于 `$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-hardware-facts/scripts/hardware_query.py`）。本地 SQLite 数据库在执行 [`.asc_harness/README.md`](../../../../README.md) 工作区初始化时预建至 `~/.cache/asc-devkit/hardware/`（未预建且缓存可写时首次查询自动按需构建），查询时以只读方式打开；独立使用时也可通过 `--db FILE` 或环境变量 `ASC_HARDWARE_DB` / `ASC_DEVKIT_CACHE_DIR` 指定路径，缺失或版本不匹配时返回错误。

## 使用路径

- 调用方式、输出格式、完整查询子命令清单和退出码见 [快速上手](references/quickstart.md)；
- 常用命令与 SQL 示例见 [命令与 SQL 速查](references/command-cookbook.md)；
- 当速查表和示例不够用时，按 [数据库结构参考](references/database-reference.md) 中的视图、表、字段和关系自行组合只读 SQL。

## 查询方式

### 先确定查询哪个架构

| 手头的线索 | 对应的架构 |
| --- | --- |
| `__NPU_ARCH__` 的取值、`dav-c310`、`DAV_3510`、`-npu-arch=dav-3510` | 架构号是 3510，直接当 `--arch` 的值 |
| 芯片型号，如 Ascend950PR、Ascend910B2 | 用 `identity --arch 型号` 查它属于哪个架构和系列 |
| SoC 版本号，如 Ascend950PR_957b、Ascend910_9391（`npu-smi info -t soc_version` 报出的名字） | 整芯片参数直接用 `specs --sku 版本号`，属于哪个架构由命令解析 |
| 系列名，如 A2、A3、A5 | `--arch A5` 可以直接用 |
| 昇腾 950 | 有 950PR 和 950DT 两个型号，都是 3510 架构 |

`--arch` 接受架构号、dav 名、枚举名、系列编码、芯片型号、规格分档或规格型号。拿不准时运行 `scripts/hardware_query.py identity`。

### 按问题选命令

下表是常用命令，完整清单见 [快速上手](references/quickstart.md#调用)。每项命令都用 `python3 scripts/hardware_query.py` 加上表中的命令参数执行（在 Skill 目录下运行；在工作区或其他目录调用时替换为 `$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-hardware-facts/scripts/hardware_query.py`）。`A` 是架构，`K` 是组件。

| 要回答的问题 | 命令参数 |
| --- | --- |
| 有哪些架构，各自覆盖了哪些事实 | `discover [--arch A]` |
| 某个存储单元多大、要求几字节对齐 | `specs --arch A --component K [--metric M]` |
| 某个 SoC 版本号有多少核、多大内存、多大带宽 | `specs --sku Ascend950PR_957b` |
| 某个型号有哪些规格分档，各档的关键参数是多少 | `binning --product Ascend950PR`、`binning --arch A --axis memory` |
| 某个规格分档的全部取值 | `specs --binning 950pr-mem128` |
| SoC 版本号是怎样编号的，某一位代表哪个档位 | `identity --arch A`，看“编号规则”表 |
| 两个架构、型号或规格型号差在哪里 | `compare --a X --b Y [--diff-only]`。比较型号时，单元格列出型号自身的取值和各规格分档的取值 |
| 用某个存储单元要注意什么 | `constraints --arch A --component K` |
| 某个接口有什么限制 | `constraints --arch A --api 接口名` |
| 两个存储单元之间能不能直接搬运，走哪条流水 | `paths --arch A --from K --to K` |
| 某个执行单元支持哪些数据类型，各种类型的算力如何 | `dtype --arch A --unit K` |
| 指令队列有多深 | `queue --arch A` |
| 架构是否支持某项特性 | `features --arch A [--feature C]` |
| 从旧架构迁移过来有哪些变化 | `changes --from A --to B [--area 领域]` |
| 文档里说法不一致的地方 | `conflicts --arch A` |
| 这条事实的出处 | `evidence KEY` |
| 不知道该查哪张表 | `search 关键词` |
| 以上都不够 | `sql "SELECT …"`，只能查询 |

`evidence` 的 `KEY` 可以是规格的 `spec_key`、约束的 `code`、通路的 `path_key`、文档分歧的 `code`，数据类型支持写成 `类型@单元:角色`（如 `int8_t@AI_CORE/AIC/CUBE:compute`），规格分档写成 `binning:档位编码`。同一个标识在多个架构下都有时，加 `--arch` 指定。

### 整芯片参数要落到规格型号

核数、内存、带宽这类整芯片参数随规格分档（Binning）变化。昇腾 950PR 有 28 核和 32 核的版本，内存有 128 GB、112 GB、84 GB 几档；核数档和内存档是两条独立的规格轴，28 核的版本可以配 128 GB，也可以配 112 GB。

1. 用户给了 SoC 版本号，用 `scripts/hardware_query.py specs --sku Ascend950PR_957b`。输出第一行是采用的取值（规格型号自己的读数优先，其次是它归属的档位，最后是型号），后面是明细。JSON 里对应 `data.conclusion` 和 `data.resolved.parameters`。
2. 只知道型号，用 `scripts/hardware_query.py binning --product Ascend950PR` 列出各档，回答里说明取值随档位而变。不要挑一个档位当成这个型号的参数。
3. 版本号没有登记，命令会按编号规则解析出核数档。这是推断，`warnings` 里会说明；回答里要写明，并提示用 `npu-smi info -t soc_version` 核实设备。内存档从编号看不出来，查不到就直说。

### 回答时遵守

1. 带上口径。同一个对象常有几个取值，区别在 `conditions` 列。例如 3510 的 UB 容量，按单个 AIV 是 256 KiB，按整个 AI Core 是 512 KiB。只报一个数会误导人。
2. 带上采信程度。`evidence` 列是 `verified` 的，说明已经对照官方原文核对；是 `partial` 的，要说明来自社区整理、实测、推断或口径不全；`unverified` 的不要当作结论。
3. 分清“查不到”和“不支持”。查询没有返回行，表示来源没有记载。通路被记为 `removed`、特性被记为 `unsupported`，才是不支持。
4. 950PR 与 950DT 分开说。两者的架构级事实相同，整芯片规格不同。用户只说“950”时，给出两者的差别，或者先问清楚是哪个型号。
5. 整芯片参数落到规格型号。按上面“整芯片参数要落到规格型号”的做法查，不要把一个档位的核数、内存说成整个型号的参数。
6. 遇到文档分歧要说明。`conflicts` 列出两种说法和模型的取舍。回答里交代存在分歧，并指出哪一种更稳妥。
7. 需要复核时给出处。`evidence KEY` 返回来源、行号和原文摘录。把它们一起给出来，对方才能自己核对。
8. 数值用原文的写法。优先读 `display` 列（如 `256 KiB`、`432 Tops`）。数值列是换算过的规范单位，直接报出来会与文档对不上。
9. 多 Die 的口径要带上。A3 系列（`Ascend910_93xx`）的核数和内存按每个 Die 计（条件 `per_die`），一个封装里有两个 Die；昇腾 950 按整个封装计。

## 写 SQL 的注意事项

- 先查视图。`v_spec`、`v_constraint`、`v_data_path`、`v_dtype_support` 等视图已经把编码换成可读名称、把条件汇总成一列。
- 只能执行一条以 `SELECT`、`WITH` 或 `VALUES` 开头的语句。写操作、`PRAGMA`、`ATTACH` 都会被拒绝，默认 10 秒超时。
- 完整的视图、表、字段、主键外键关系见 [数据库结构参考](references/database-reference.md)；也可以运行 `scripts/hardware_query.py dictionary --table 表名`。执行 SQL 用 `scripts/hardware_query.py sql "SELECT …"`。
- 连接表时用 `*_id` 整数键，筛选时用 `code`、`node_key`、`spec_key` 这类稳定的标识。视图里通常已经带了这些标识；所有查询都要带架构条件。

模型覆盖了什么、里面有哪些概念，见 [模型概览](references/model-overview.md)。

## 交接契约

- 输入字段 平台（架构或芯片型号）、问题（资源或约束）
- 输出字段 硬件事实（数值与单位）、适用范围（型号与架构）、出处（原文与行号）
- 公共契约来源 硬件事实库收录的芯片规格和架构手册
- 契约版本 随来源（查询结果中的数据库指纹和来源文档修订号）

## 独立验收

- 输入 目标平台、查询条件和只读硬件事实库。
- 交付 返回匹配的规格、单位、适用范围与可核对出处。
- 缺项 版本不匹配或未命中时报告错误及缺失条件。
- 边界 不修改数据库或推测其他型号的参数。
