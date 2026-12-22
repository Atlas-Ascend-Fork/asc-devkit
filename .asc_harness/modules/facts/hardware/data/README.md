# 数据文件

模型的数据保存在这里，一张表一个 CSV，按领域分目录。`schema.sql` 定义表结构，`build_db.py` 把这些 CSV 装进 SQLite 并做校验，`query.py` 负责查询。改数据只需要改 CSV，不要手工改数据库。

## 目录

| 目录 | 文件 | 对应的表 | 内容 |
| --- | --- | --- | --- |
| [identity/](identity/) | `npu_arch.csv` | `npu_arch` | 架构：架构号、dav 名、枚举名、内核形态 |
| | `product_series.csv` | `product_series` | 产品系列及其所属架构 |
| | `product.csv` | `product` | 芯片型号，如 Ascend950PR、Ascend950DT |
| | `binning.csv` | `binning` | 规格分档（Binning）：某系列在某条规格轴上的一个档位，如 950PR 的 28 核档、112 GB 档 |
| | `sku.csv` | `sku` | 规格型号，即 SoC 版本号，如 Ascend950PR_9579 |
| | `sku_binning.csv` | `sku_binning` | 规格型号归属哪个档位：每条规格轴上至多一个 |
| | `sku_code_rule.csv`、`sku_code_rule_segment.csv` | `sku_code_rule`、`sku_code_rule_segment` | SoC 版本号的编号规则，以及每个位段取值对应的档位 |
| [topology/](topology/) | `component_type.csv` | `component_type` | 组件类型词表 |
| | `component.csv` | `component` | 每个架构的组件树：节点、父节点、实例数 |
| | `component_relation.csv` | `component_relation` | 组件之间的关系，如同核共享 Scalar |
| [vocabulary/](vocabulary/) | `metric.csv` | `metric` | 指标编码，如 `capacity`、`alignment` |
| | `unit_dimension.csv`、`unit.csv` | `unit_dimension`、`unit` | 量纲与单位，含换算到基本单位的倍率 |
| | `data_type.csv` | `data_type` | 数据类型：位宽、尾数与指数位数、简写 |
| | `pipeline.csv` | `pipeline` | 指令流水线 |
| | `condition.csv` | `condition` | 条件编码：规格和约束在什么前提下成立 |
| [spec/](spec/) | `spec_value.csv` | `spec_value` | 规格数值，模型里最大的一张表 |
| | `dtype_support.csv` | `dtype_support` | 各执行单元支持的数据类型、矩阵形状、相对算力 |
| | `instruction_queue.csv` | `instruction_queue` | 指令队列深度 |
| [path/](path/) | `data_path.csv` | `data_path` | 存储单元之间的数据通路 |
| [constraint/](constraint/) | `constraint_category.csv` | `constraint_category` | 约束类别词表 |
| | `hardware_constraint.csv` | `hardware_constraint` | 硬件约束、适用组件、受影响的接口、解决建议 |
| [feature/](feature/) | `feature.csv` | `feature` | 特性编码 |
| | `arch_feature.csv` | `arch_feature` | 各架构对特性的支持情况 |
| [change/](change/) | `arch_change.csv` | `arch_change` | 从一个架构迁移到另一个架构时的变化 |
| [caveat/](caveat/) | `doc_conflict.csv` | `doc_conflict` | 文档之间说法不一致的地方，以及模型的取舍 |
| [provenance/](provenance/) | `source_document.csv` | `source_document` | 来源清单：文档、仓库提交号、文件哈希 |

`schema_meta`、`data_dictionary` 在构建时生成，不需要数据文件。下面这些关联表由列表列展开得到，同样没有数据文件：`spec_condition`、`data_path_condition`、`constraint_condition`、`constraint_component`、`constraint_api`、`arch_change_api`。

`data/` 下必须恰好有其余每一张表的数据文件。少一个或多一个，构建都会报错并指出文件名。

## 写法约定

### 用自然键，不用编号

CSV 里一律写编码：架构号（`3510`）、组件的 `node_key`（`AI_CORE/AIV/UB`）、来源的 `source_key`（`devkit-arch-3510`）、指标、单位、条件、特性的编码。数据库里的整数主键和外键由构建时生成，CSV 里不出现。

规格分档和规格型号用各自的编码引用：档位编码（`950pr-mem128`）、规格型号的编码就是 SoC 版本号（`Ascend950PR_9579`）、编号规则的编码（`950pr-suffix`）。

组件前面要不要带架构号，取决于引用的是哪一种东西：

- `component.csv` 的 `node_key` 在同一个架构内唯一，所以 `component`、`spec_value`、`dtype_support`、`data_path` 这些表已经用 `arch` 列圈定了架构，组件列直接写 `node_key`。
- `hardware_constraint` 的 `applies_to` 和 `affects` 一条约束可以涉及多个架构的组件，写成 `架构:node_key`，多个之间用 `;` 分隔，例如 `3510:AI_CORE/AIC/L0A;3510:AI_CORE/AIC/L0B`。

### 列表列

一个单元格里放多个值时，按下表拆成关联表：

| 表 | 列 | 分隔符 | 展开成 |
| --- | --- | --- | --- |
| `spec_value`、`data_path`、`hardware_constraint` | `conditions` | `+` | `spec_condition`、`data_path_condition`、`constraint_condition` |
| `hardware_constraint` | `applies_to`、`affects` | `;` | `constraint_component`，`role` 列区分适用和影响 |
| `hardware_constraint` | `api` | `;` | `constraint_api`，每项写成 `接口:影响\|说明` |
| `arch_change` | `api` | `+` | `arch_change_api` |

`api` 里的“影响”取 `removed`（该架构已删除）、`unsupported`（不支持）、`restricted`（部分场景不支持）、`affected`（行为或性能受影响）之一。

### 规格分档与规格型号怎么登记

芯片按完整规格设计，量产时衍生出多个规格版本，这就是规格分档。相关的四个文件这样写：

`identity/binning.csv` 的一行是某系列在某条规格轴上的一个档位。`axis` 取 `ai_core`（核数）、`memory`（内存容量）、`clock`、`cpu`、`dvpp`。编码写成“系列短名-轴-取值”，如 `950pr-cube28`、`a3-mem64`。档位的取值（这一档的核数、算力、内存容量）登记在 `spec_value.csv` 里，`binning` 列写档位编码。

`identity/sku.csv` 的一行是一个 SoC 版本号，也就是 `platform_config` 目录下配置文件的名字、`npu-smi info -t soc_version` 报出的名字。`product` 写它所属的型号。

`identity/sku_binning.csv` 的一行是一条归属。一个规格型号在每条规格轴上至多归属一个档位，并且只能归属它自己系列的档位，这两条由触发器强制。核数档的归属来自编译器目标表；内存档只有在查到依据（设备读数、社区资料）时才登记，查不到就留空，不要按核数档推断。

`identity/sku_code_rule.csv` 和 `sku_code_rule_segment.csv` 每个系列一条规则。`pattern` 是整条匹配的正则，里面的命名分组就是位段；位段表登记每个位段的每个取值对应哪个档位。规则是从编译器目标表归纳的，`evidence` 写 `partial`。

`spec_value.csv` 里整芯片参数挂在哪一层，看它对谁成立：

| 对谁成立 | 写在哪一列 | 例子 |
| --- | --- | --- |
| 某个档位的所有规格型号 | `binning` | 28 核档的算力、112 GB 档的内存容量 |
| 整个型号 | `product` | AI Die 个数、AI CPU 配置、内存模块数 |
| 只对某个规格型号 | `sku` | 它的主频、在它上面读到的实测带宽 |

查询时的取值顺序是规格型号自己的读数、所属档位、型号。一行规格只写一个对象列（`component` 可以和 `sku` 同时出现）。

多 Die 封装要写明口径：A3 系列的核数和内存按每个 Die 计，条件写 `per_die`；型号的 `device_scope`（`package` 还是 `die`）和 `ai_die_count` 登记在型号上。

### 每条事实都带出处

事实表都有 `evidence`、`source`、`source_line`、`source_quote` 四列，含义见下表。`evidence` 为 `verified` 的行必须填 `source_quote`，而且这句话要能在 `source_line` 指向的那一行原文里找到，构建时会逐条比对。

| `evidence` | 含义 |
| --- | --- |
| `verified` | 官方文档或厂商规格明确记载，并且已经对着原文核对过 |
| `partial` | 有来源，但属于社区整理、实测数据、按规律归纳的推断，或者原文的口径不完整 |
| `unverified` | 来源之间互相矛盾，或者找不到可以复核的出处 |

`doc_conflict.csv` 例外：它登记的正是两个来源的分歧，所以两侧各有一组 `statement`、`source`、`line`，`resolution` 写模型最终采用哪一边、为什么。

### 数值怎么存

`spec_value` 的取值三选一：`value_numeric`、`value_text`、`value_boolean` 只填一个。

- 数值统一换算成基本单位再存：容量用字节（`B`），频率用 `Hz`，算力用 `op/s`，个数用 `count`。原文的写法放在 `value_text`，例如数值 `262144`、原文 `256KB`。
- `unit.csv` 的 `scale_to_base` 记录每个单位换算到基本单位的倍率，`v_spec` 视图用它把数值还原成好读的写法。
- `value_kind` 说明这个数是怎么来的：`declared` 是原文直接给的，`measured` 是实测的，`derived` 是由其他规格算出来的。`derived` 的行要在 `derivation` 里写算式。
- `bound` 说明取值的性质：`exact` 是确定值，`max` 是上限，`typical` 是典型值。

`data_path` 的 `bandwidth` 单位固定为字节每拍，`dtype_support` 的 `relative_value` 是相对 `baseline_data_type` 的倍数或比例，由 `relative_kind`（`speedup` 或 `fraction`）说明。

### 枚举取值

| 列 | 取值 |
| --- | --- |
| `hardware_constraint.nature` | `hard` 硬件限制 / `soft` 建议性的 / `capacity` 容量上限 |
| `hardware_constraint.severity` | `blocking` 不满足就出错 / `warning` 可能出错或降速 / `info` 了解即可 |
| `data_path.status` | `supported` / `added` 新架构新增 / `inherited` 沿用 / `conditional` 有条件支持 / `removed` 新架构已删除 |
| `data_path.direction` | `one_way` / `both_ways` |
| `dtype_support.scope` | `arch` 整个架构的语言层面 / `unit` 某个执行单元 |
| `dtype_support.role` | `compute` / `load` / `quantize` / `dequantize` / `channel_merge` / `channel_split` / `relative_perf` / `language` |
| `arch_feature.support` | `supported` / `unsupported` / `emulated` 由软件模拟 |
| `instruction_queue.depth` | 留空表示原文没有记载，写 `0` 表示该核上没有这条指令队列 |

## 改数据的步骤

1. 新增的来源先在 `provenance/source_document.csv` 登记，填上仓库提交号和文件哈希。编译器目标表这类开源仓里的规格表，`doc_kind` 写 `compiler-target-table`；官方开源仓的使用文档写 `opensource-doc`。
2. 改对应的 CSV。需要新指标、新条件、新特性或新组件类型时，先在词表或 `topology/component.csv` 里补上，再写事实。新增规格型号时先看它所属的系列有哪些档位，在 `sku_binning.csv` 里登记归属，整芯片参数写在档位上，不要重复写到规格型号上。
3. 运行 `python3 build_db.py --output /tmp/hardware.sqlite3 --force` 重建数据库并跑全部校验；再运行 `python3 query.py check --db /tmp/hardware.sqlite3` 可单独复查校验项。
4. 运行 `python3 -m unittest discover -s tests`。问题集里的每个问题都带着预期答案，数据一改就能发现哪些答案变了。
5. 如果改了 `schema.sql`，重新运行 `python3 scripts/build_docs.py`、`python3 scripts/render_erd.py` 和 `python3 scripts/render_erd_conceptual.py`，让数据字典和实体关系图跟上；安装或 update asc-harness 时会按新的数据指纹重建本地数据库。
