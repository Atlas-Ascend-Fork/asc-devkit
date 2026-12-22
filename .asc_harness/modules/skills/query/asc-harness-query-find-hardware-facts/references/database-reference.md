# 数据库结构与查询参考

由 `scripts/build_docs.py` 根据 `schema.sql` 和当前数据库生成，不要手工修改。速查表和示例不够用时，先按本文理解视图、表、字段和关系，再自由组合只读 SQL。

## 使用约定

- 先查视图。`v_*` 视图已经完成常用连接、编码到名称的转换和条件汇总；需要更细过滤再回到基表。
- 事实表按 `npu_arch_id` / `arch_code` 归属架构，写 SQL 时一定带上架构条件。
- 表之间用 `*_id` 外键 JOIN；筛选和展示用 `arch_code`、`node_key`、`spec_key`、`path_key`、`code` 等字段。
- `conditions` 是 `condition.code` 用 `+` 连接；空值表示无条件或在默认配置下成立。
- 事实行带 `evidence`、`source_key`、`source_line`（命令输出另拼 `source`），`evidence` 取 `verified` / `partial` / `unverified`。
- 没有返回行表示来源没有记载；通路状态 `removed`、特性 `unsupported` 才表示不支持。
- `sql` 只接受一条以 `SELECT`、`WITH` 或 `VALUES` 开头的语句。

## 领域总览

| 领域 | 编码 | 数据表 | 只读视图 |
| --- | --- | --- | --- |
| 来源 | `provenance` | `source_document` | `v_source` |
| 身份 | `identity` | `binning`、`npu_arch`、`product`、`product_series`、`sku`、`sku_binning`、`sku_code_rule`、`sku_code_rule_segment` | `v_arch`、`v_binning`、`v_product`、`v_product_binning`、`v_sku`、`v_sku_code_rule` |
| 拓扑 | `topology` | `component`、`component_relation`、`component_type` | `v_component` |
| 词表 | `vocabulary` | `condition`、`data_type`、`metric`、`pipeline`、`unit`、`unit_dimension` | — |
| 规格 | `spec` | `dtype_support`、`instruction_queue`、`spec_condition`、`spec_value` | `v_dtype_support`、`v_queue_depth`、`v_spec` |
| 通路 | `path` | `data_path`、`data_path_condition` | `v_data_path` |
| 约束 | `constraint` | `constraint_api`、`constraint_category`、`constraint_component`、`constraint_condition`、`hardware_constraint` | `v_component_constraint`、`v_constraint` |
| 特性 | `feature` | `arch_feature`、`feature` | `v_feature` |
| 变更 | `change` | `arch_change`、`arch_change_api` | `v_change` |
| 分歧 | `caveat` | `doc_conflict` | `v_conflict` |
| 元数据 | `meta` | `data_dictionary`、`schema_meta` | `v_coverage` |

## 表之间的关系

核心关系链：
- 身份：`npu_arch` → `product_series` → `product` → `sku`；`product_series` 还派生 `binning` 与 `sku_code_rule`。
- 归属：`sku` 通过 `sku_binning` 在每条规格轴上归属一个 `binning`；`sku_code_rule_segment` 把编号位段映射到档位。
- 拓扑：`component` 通过 `parent_id` 组成组件树，其 `component_type_id` 指向 `component_type`。
- 事实：`spec_value`、`data_path`、`hardware_constraint`、`dtype_support` 等引用 `npu_arch`，并分别用组件、型号、规格分档、规格型号、指标、单位等外键描述对象。
- 多对多：`spec_condition`、`data_path_condition`、`constraint_condition`、`constraint_component`、`constraint_api`、`arch_change_api`、`arch_feature` 等关联表由列表列展开。
- 溯源：事实表的 `source_id` 指向 `source_document`；`doc_conflict` 分别引用来源甲、来源乙，以及相关规格。

### 外键关系（JOIN 路径）

- `source_document.npu_arch_id` → `npu_arch.npu_arch_id`：文档主体描述的架构；跨架构文档为空；被引用列：主键
- `binning.series_id` → `product_series.series_id`：所属产品系列；被引用列：主键
- `binning.source_id` → `source_document.source_id`：来源；被引用列：主键
- `npu_arch.source_id` → `source_document.source_id`：来源；被引用列：主键
- `product.series_id` → `product_series.series_id`：所属产品系列；被引用列：主键
- `product.source_id` → `source_document.source_id`：来源；被引用列：主键
- `product_series.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `product_series.source_id` → `source_document.source_id`：来源；被引用列：主键
- `sku.product_id` → `product.product_id`：所属芯片型号；被引用列：主键
- `sku.source_id` → `source_document.source_id`：来源；被引用列：主键
- `sku_binning.binning_id` → `binning.binning_id`：归属的规格分档；被引用列：主键
- `sku_binning.sku_id` → `sku.sku_id`：规格型号；被引用列：主键
- `sku_binning.source_id` → `source_document.source_id`：来源；被引用列：主键
- `sku_code_rule.series_id` → `product_series.series_id`：规则适用的产品系列；被引用列：主键
- `sku_code_rule.source_id` → `source_document.source_id`：来源；被引用列：主键
- `sku_code_rule_segment.binning_id` → `binning.binning_id`：该取值对应的规格分档；为空表示没有对应的档位；被引用列：主键
- `sku_code_rule_segment.rule_id` → `sku_code_rule.rule_id`：所属规则；被引用列：主键
- `sku_code_rule_segment.source_id` → `source_document.source_id`：来源；被引用列：主键
- `component.component_type_id` → `component_type.component_type_id`：组件类型；被引用列：主键
- `component.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `component.parent_id` → `component.component_id`：父节点；架构根为空；被引用列：主键
- `component.source_id` → `source_document.source_id`：来源；被引用列：主键
- `component_relation.dst_component_id` → `component.component_id`：关系客体；被引用列：主键
- `component_relation.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `component_relation.source_id` → `source_document.source_id`：来源；被引用列：主键
- `component_relation.src_component_id` → `component.component_id`：关系主体，如 Cube 计算单元；被引用列：主键
- `condition.data_type_id` → `data_type.data_type_id`：条件涉及的数据类型；被引用列：主键
- `condition.unit_id` → `unit.unit_id`：区间边界使用的单位；被引用列：主键
- `metric.unit_dimension_id` → `unit_dimension.unit_dimension_id`：取值的量纲；文本型指标为空；被引用列：主键
- `unit.unit_dimension_id` → `unit_dimension.unit_dimension_id`：所属量纲；被引用列：主键
- `dtype_support.baseline_data_type_id` → `data_type.data_type_id`：相对取值的基准类型；被引用列：主键
- `dtype_support.component_id` → `component.component_id`：unit 层级对应的单元；arch 层级为空；被引用列：主键
- `dtype_support.data_type_id` → `data_type.data_type_id`：数据类型。compute 行是接口操作数的类型；以 HF32 计算时记为 hf32，表示把 FP32 操作数舍入成 HF32 再算；被引用列：主键
- `dtype_support.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `dtype_support.paired_data_type_id` → `data_type.data_type_id`：成对出现时的另一个类型：Cube 计算是第二个操作数的类型（int4、fp4、fp8 的两种子类型混算时与 data_type 不同），随路量化与反量化是输出类型；被引用列：主键
- `dtype_support.source_id` → `source_document.source_id`：来源；被引用列：主键
- `instruction_queue.component_id` → `component.component_id`：执行这些指令的单元，如 Vector 计算单元、MTE1；被引用列：主键
- `instruction_queue.core_component_id` → `component.component_id`：指令队列所在的核，如 AIC、AIV、AI_CORE；被引用列：主键
- `instruction_queue.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `instruction_queue.pipeline_id` → `pipeline.pipeline_id`：对应的流水线；被引用列：主键
- `instruction_queue.source_id` → `source_document.source_id`：来源；被引用列：主键
- `spec_condition.condition_id` → `condition.condition_id`：生效条件；被引用列：主键
- `spec_condition.spec_id` → `spec_value.spec_id`：规格；被引用列：主键
- `spec_value.binning_id` → `binning.binning_id`：对象四：规格分档；取值适用于归属该档位的全部规格型号；被引用列：主键
- `spec_value.component_id` → `component.component_id`：对象一：组件（架构级规格）；与 sku_id 同时出现表示在该 SKU 上观测到的组件规格；被引用列：主键
- `spec_value.metric_id` → `metric.metric_id`：度量的指标；被引用列：主键
- `spec_value.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；由对象推导而来，冗余存放便于按架构过滤；被引用列：主键
- `spec_value.product_id` → `product.product_id`：对象二：芯片型号；不能与 sku_id 同时出现；被引用列：主键
- `spec_value.sku_id` → `sku.sku_id`：对象三：规格型号；被引用列：主键
- `spec_value.source_id` → `source_document.source_id`：来源；被引用列：主键
- `spec_value.unit_id` → `unit.unit_id`：数值单位：与指标同量纲，默认用规范单位；无法换算的计数单位（如 DataBlock）可以直接使用；被引用列：主键
- `data_path.dst_component_id` → `component.component_id`：目的存储单元；被引用列：主键
- `data_path.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `data_path.pipeline_id` → `pipeline.pipeline_id`：负责搬运的流水线；被引用列：主键
- `data_path.source_id` → `source_document.source_id`：来源；被引用列：主键
- `data_path.src_component_id` → `component.component_id`：源存储单元；被引用列：主键
- `data_path.via_component_id` → `component.component_id`：中间经过的单元；直连为空；被引用列：主键
- `data_path_condition.condition_id` → `condition.condition_id`：生效条件；被引用列：主键
- `data_path_condition.data_path_id` → `data_path.data_path_id`：数据通路；被引用列：主键
- `constraint_api.constraint_id` → `hardware_constraint.constraint_id`：约束；被引用列：主键
- `constraint_component.component_id` → `component.component_id`：涉及的组件；被引用列：主键
- `constraint_component.constraint_id` → `hardware_constraint.constraint_id`：约束；被引用列：主键
- `constraint_condition.condition_id` → `condition.condition_id`：生效条件；被引用列：主键
- `constraint_condition.constraint_id` → `hardware_constraint.constraint_id`：约束；被引用列：主键
- `hardware_constraint.category_id` → `constraint_category.category_id`：约束分类；被引用列：主键
- `hardware_constraint.data_path_id` → `data_path.data_path_id`：关联的数据通路；被引用列：主键
- `hardware_constraint.feature_code` → `feature.code`：关联的特性；被引用列：主键：特性编码
- `hardware_constraint.npu_arch_id` → `npu_arch.npu_arch_id`：所属架构；被引用列：主键
- `hardware_constraint.related_spec_id` → `spec_value.spec_id`：关联的规格值，如容量上限、计数器上限；被引用列：主键
- `hardware_constraint.source_id` → `source_document.source_id`：来源；被引用列：主键
- `arch_feature.feature_code` → `feature.code`：特性；被引用列：主键：特性编码
- `arch_feature.npu_arch_id` → `npu_arch.npu_arch_id`：架构；被引用列：主键
- `arch_feature.source_id` → `source_document.source_id`：来源；被引用列：主键
- `arch_change.from_arch_id` → `npu_arch.npu_arch_id`：变更前的架构；被引用列：主键
- `arch_change.source_id` → `source_document.source_id`：来源；被引用列：主键
- `arch_change.to_arch_id` → `npu_arch.npu_arch_id`：变更后的架构；被引用列：主键
- `arch_change_api.change_id` → `arch_change.change_id`：架构变更；被引用列：主键
- `doc_conflict.npu_arch_id` → `npu_arch.npu_arch_id`：涉及的架构；跨架构分歧为空；被引用列：主键
- `doc_conflict.related_spec_id` → `spec_value.spec_id`：模型保留的取值；被引用列：主键
- `doc_conflict.source_a_id` → `source_document.source_id`：来源甲；被引用列：主键
- `doc_conflict.source_b_id` → `source_document.source_id`：来源乙；被引用列：主键

## 只读视图（优先使用）

### 来源（`provenance`）

#### `v_source`

v_source：来源清单及每份来源支撑了多少条事实。

涉及表：`spec_value`、`dtype_support`、`data_path`、`hardware_constraint`、`component`、`component_relation`、`instruction_queue`、`arch_feature`、`arch_change`、`npu_arch`、`product_series`、`product`、`sku`、`binning`、`sku_binning`、`sku_code_rule`、`sku_code_rule_segment`、`doc_conflict`、`source_document`

| 列 | 说明 |
| --- | --- |
| source_id | 来源主键 |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| title | 文档标题 |
| publisher | 发布方，如 Huawei、cann 社区 |
| tier | 来源等级：official-doc 官方文档 / vendor-spec 厂商规格（白皮书）/ community-derived 社区按芯片配置整理 / knowledge-card 社区知识卡 |
| doc_kind | 文档类型：arch-spec 架构说明 / hardware-constraints 硬件约束 / architecture-overview 基本架构 / migration-guide 迁移指南 / api-reference API 参考 / perf-appendix 性能附录 / facts-json 架构事实表 / arch-guide 架构指南 / platform-config 芯片配置汇总 / whitepaper 白皮书 / knowledge-card 知识卡 / compiler-target-table 编译器目标规格表 / opensource-doc 官方开源仓文档 |
| repo | 托管仓库名，如 asc-devkit；非仓库来源为空 |
| path | 仓库内路径或文件名 |
| url | 固定到提交号的在线地址 |
| commit_hash | 取数时固定的仓库提交号（40 位） |
| sha256 | 取数文件的 SHA-256，用于确认本地副本与登记版本一致 |
| arch_code | 文档主体描述的架构；跨架构为空 |
| product_scope | 原文声明适用的产品范围 |
| retrieved_at | 取数日期，格式 YYYY-MM-DD |
| fact_count | 该来源支撑的事实条数 |

### 身份（`identity`）

#### `v_arch`

v_arch：架构总览，每个架构一行（有哪些系列和型号、覆盖了多少事实）。

涉及表：`product_series`、`product`、`component`、`spec_value`、`data_path`、`hardware_constraint`、`arch_feature`、`npu_arch`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 架构主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| name | 架构正式名称 |
| dav_code | 编译标识前缀，如 dav-c310 |
| enum_name | 架构枚举名，写作 DAV_<架构号> |
| core_mode | 核形态：coupled 耦合（Cube、Vector 同核部署，共用一个 Scalar）/ separated 分离（Cube Core 与 Vector Core 分核部署） |
| vector_arch | Vector 侧的编程架构，如 Membase、Regbase+SIMT |
| evidence | 采信程度：verified / partial / unverified |
| description | 架构的概括说明 |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| series_codes | 该架构下的产品系列编码，逗号分隔 |
| products | 该架构下的芯片型号，逗号分隔 |
| components | 该架构登记的组件数 |
| arch_specs | 该架构的组件级规格数 |
| data_paths | 该架构登记的数据通路数 |
| constraint_count | 该架构的硬件约束数 |
| feature_count | 该架构的特性记录数 |

#### `v_binning`

v_binning：规格分档一览，每个档位一行：所属系列与型号、这条轴上的关键参数、归属的 SKU。

涉及表：`product`、`sku_binning`、`sku`、`spec_value`、`metric`、`binning`、`product_series`、`npu_arch`、`source_document`

| 列 | 说明 |
| --- | --- |
| binning_id | 规格分档主键 |
| binning_code | 规格分档编码，如 950pr-cube28 |
| series_code | 所属产品系列编码 |
| series_name | 所属产品系列名称 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| axis | 分档依据的规格轴：ai_core 核数 / memory 片上内存容量 / clock 主频 / cpu AI CPU 配置 / dvpp 媒体预处理配置 |
| name | 分档显示名，如 28 个 Cube Core 档 |
| description | 分档含义说明 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| notes | 备注：口径、推测依据或限制说明 |
| products | 该系列下的芯片型号，逗号分隔 |
| skus | 归属该档位的规格型号，逗号分隔 |
| sku_count | 归属该档位的规格型号数 |
| cube_core_count | 该档位的 Cube Core 数 |
| vector_core_count | 该档位的 Vector Core 数 |
| clock_frequency_hz | 该档位主频，赫兹 |
| hbm_capacity_bytes | 该档位内存容量，字节 |
| hbm_bandwidth_bytes_per_s | 该档位内存带宽，字节/秒 |
| l2_cache_bytes | 该档位 L2 Cache 容量，字节 |

#### `v_product`

v_product：芯片型号及其所属系列、架构。binnings 是它适用的规格分档（见 v_product_binning）。

涉及表：`sku`、`spec_value`、`metric`、`product`、`product_series`、`npu_arch`

| 列 | 说明 |
| --- | --- |
| product_id | 芯片型号主键 |
| product_code | 芯片型号编码 |
| series_code | 所属产品系列编码 |
| series_name | 所属产品系列名称 |
| soc_version | 该系列芯片共用的 SocVersion 字符串，如 ASCEND910B |
| doc_label | API 文档“产品支持情况”中使用的标签，如 950、A3、910b，用于检索文档 |
| workload | 负载定位，如 训练、推理 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| unified_call_name | 统一芯片调用名（小写），脚本与测试优先用它指代芯片 |
| soc_enum_name | SocVersion 枚举名 |
| positioning | 型号定位说明 |
| evidence | 采信程度：verified / partial / unverified |
| skus | 该型号的规格型号，逗号分隔 |
| binnings | 该型号适用的规格分档，逗号分隔 |
| ai_die_count | 封装内 AI Die 个数 |
| device_scope | 一个设备的范围：package 整个封装 / die 单个 Die |
| spec_count | 型号级规格条目数 |

#### `v_product_binning`

v_product_binning：某个芯片型号适用哪些规格分档。档位登记在系列一级，这里按型号展开， basis 说明依据： sku     该型号的规格型号登记了这个归属； series  档位登记在型号所属的系列下，还没有任何规格型号归属，且该系列只有这一个型号。 一个系列有多个型号时不摊派，这样的档位只在 v_binning 里可见。

涉及表：`product`、`sku`、`sku_binning`、`binning`

| 列 | 说明 |
| --- | --- |
| product_id | 芯片型号主键 |
| product_code | 芯片型号编码 |
| binning_id | 规格分档主键 |
| binning_code | 规格分档编码 |
| axis | 分档依据的规格轴：ai_core 核数 / memory 片上内存容量 / clock 主频 / cpu AI CPU 配置 / dvpp 媒体预处理配置 |
| basis | 适用依据：sku 有规格型号登记归属；series 无规格型号归属且该系列只有一个型号 |

#### `v_sku`

v_sku：规格型号、归属的规格分档及整芯片关键参数。参数先取 SKU 自己登记的读数，没有再取 所属档位的取值；同一指标登记了多行时取最大值（带宽按访问方式分行时不能直接引用这一列）。 没有登记的参数为空。

涉及表：`sku_binning`、`binning`、`spec_value`、`metric`、`sku`、`product`、`product_series`、`npu_arch`、`source_document`

| 列 | 说明 |
| --- | --- |
| sku_id | 规格型号主键 |
| sku_code | SoC 版本号（规格型号编码） |
| form | 产品形态，如 Server、PCIE |
| product_code | 所属芯片型号 |
| series_code | 所属产品系列 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| platform_config_sha | 该 SKU 的 platform_config 文件 SHA-256 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| notes | 备注：口径、推测依据或限制说明 |
| binnings | 归属的规格分档编码，用 + 连接 |
| cube_core_count | 按“规格型号自身→所属档位”解析后的 Cube Core 数 |
| vector_core_count | 按“规格型号自身→所属档位”解析后的 Vector Core 数 |
| clock_frequency_hz | 解析后的主频，赫兹 |
| hbm_capacity_bytes | 解析后的内存容量，字节 |
| hbm_bandwidth_bytes_per_s | 解析后的内存带宽，字节/秒 |
| l2_cache_bytes | 解析后的 L2 Cache 容量，字节 |

#### `v_sku_code_rule`

v_sku_code_rule：SoC 版本号的编号规则，每个位段取值一行：规则属于哪个系列、这个取值对应哪个 规格分档（binning_code 为空表示登记了这个取值，但它不带来新的档位）。 没有登记为规格型号的版本号按这套规则解析，specs --sku 会给出推断结果和采信程度。

涉及表：`sku_code_rule`、`product_series`、`npu_arch`、`source_document`、`sku_code_rule_segment`、`binning`

| 列 | 说明 |
| --- | --- |
| rule_code | 编号规则编码 |
| series_code | 适用产品系列 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| pattern | 整串匹配 SoC 版本号的正则表达式，命名分组即位段 |
| rule_evidence | 编号规则本身的采信程度 |
| rule_source_key | 编号规则的来源 |
| rule_source_line | 编号规则在来源中的行号 |
| rule_notes | 编号规则的备注 |
| segment | 位段名，即正则里命名分组的名字，如 core |
| value | 位段取值，区分大小写逐字比较 |
| binning_code | 该取值对应的规格分档；无对应为空 |
| binning_axis | 对应分档的规格轴 |
| evidence | 位段取值的采信程度 |
| source_key | 位段取值的来源 |
| source_line | 位段取值在来源中的行号 |
| notes | 位段取值的备注 |

### 拓扑（`topology`）

#### `v_component`

v_component：组件树，每个节点一行。base_specs 汇总了该节点上不带条件的规格。

涉及表：`spec_value`、`metric`、`spec_condition`、`component`、`npu_arch`、`component_type`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| node_key | 从架构根节点 SYSTEM 的下一级开始的路径，用 / 分隔，如 AI_CORE/AIV/UB；根节点自身写作 SYSTEM |
| name | 组件名称 |
| type_code | 组件类型编码 |
| type_category | 组件类型分类 |
| type_description | 组件类型说明 |
| parent_key | 父组件 node_key；顶层为空 |
| instance_count | 相对父节点的实例数，如分离模式下 AI_CORE 下有 2 个 AIV；整芯片核数见规格表的 cube_core_count 等指标 |
| is_logical | 1 表示文档为说明归属而划分的逻辑节点，不是独立的物理单元 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| base_specs | 该组件无条件规格的“指标=值”摘要，分号分隔 |

### 规格（`spec`）

#### `v_dtype_support`

v_dtype_support：数据类型支持矩阵。scope 为 arch 的行是语言层面可用的类型（unit_key 为空）； scope 为 unit 的行描述某个执行单元的能力：compute 计算、load 搬入、quantize/dequantize 随路量化（data_type 是输入，paired_data_type 是输出）、relative_perf 相对算力 （relative_kind 为 speedup 倍数或 fraction 占比，baseline_data_type 是比较基准）。

涉及表：`dtype_support`、`npu_arch`、`data_type`、`component`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| scope | 记录层级：unit 计算或搬运单元 / arch 架构（语言层面） |
| unit_key | 执行单元 node_key；scope=arch 时为空 |
| data_type | 数据类型编码；quantize/dequantize 行表示输入类型 |
| paired_data_type | 配对类型；quantize/dequantize 行表示输出类型 |
| role | 用途：compute 参与计算 / load 搬入 / store 搬出 / quantize 随路量化 / dequantize 随路反量化 / channel_merge 通道合并 / channel_split 通道拆分 / relative_perf 相对算力说明 / language 语言层面可用 |
| support | 支持情况：supported / unsupported / emulated |
| matrix_m | Cube 每拍计算的 M 方向并行度 cube_m |
| matrix_k | Cube 每拍计算的 K 方向并行度 cube_k |
| matrix_n | Cube 每拍计算的 N 方向并行度 cube_n |
| k0 | L0 上 K 方向最小分形大小，决定 Mmad 对 K 的对齐粒度 |
| relative_kind | relative_value 的含义：fraction 相对基准的比值 / speedup 相对基准的加速倍数 |
| relative_value | 相对取值，配合 relative_kind 与 baseline_data_type 读 |
| baseline_data_type | 相对算力的基准数据类型 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| source_quote | 来源原文摘录 |
| notes | 备注：口径、推测依据或限制说明 |

#### `v_queue_depth`

v_queue_depth：各核的指令队列深度。

涉及表：`instruction_queue`、`npu_arch`、`component`、`pipeline`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| core_key | 核组件 node_key，如 AI_CORE/AIC |
| unit_key | 执行单元 node_key |
| unit_name | 执行单元名称 |
| pipeline | 流水线编码 |
| depth | 队列深度（可缓存的指令条数）；为空表示该核上没有这条指令队列 |
| meaning | depth 的文字解释；depth 为空时表示该核没有这条队列 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| notes | 备注：口径、推测依据或限制说明 |

#### `v_spec`

v_spec：规格总表，每条规格一行。 display 列把规范单位换算成便于阅读的写法：字节按二进制换算成 KiB、MiB、GiB，带宽与算力按 千进制，频率用 GHz、MHz。数值先保留 6 位小数，再去掉末尾的 0 和小数点，整数不带小数点；计数类指标 （单位是“个”）不显示单位。sku_code 非空的行是某个规格型号上登记或实测到的组件数值。

涉及表：`spec_condition`、`condition`、`spec_value`、`npu_arch`、`metric`、`unit`、`component`、`product`、`sku`、`binning`、`source_document`

| 列 | 说明 |
| --- | --- |
| spec_id | 规格主键 |
| spec_key | 稳定标识，建议写成 <对象>-<指标>[-<条件后缀>] |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| npu_arch_id | 所属架构的整数主键 |
| subject | 规格描述的对象：组件 node_key、芯片型号、规格分档或规格型号编码 |
| sku_code | 登记或实测在具体规格型号上时的规格型号编码 |
| binning_code | 规格分档编码（subject_kind=binning 时） |
| subject_kind | 对象类型：component / product / binning / sku / sku_component |
| sku_component | 规格型号上的组件实测描述 |
| metric_code | 指标编码 |
| metric_name | 指标名称 |
| runtime_query | 运行时取值的接口，如 GetCoreMemSize(CoreMemType::UB)；无法运行时获取的为空 |
| value_numeric | 数值型取值，已换算成规范单位 |
| value_text | 文本型取值，或原文写法 |
| value_boolean | 布尔型取值，0 为假、1 为真 |
| unit_code | 规范单位编码 |
| conditions | 生效条件编码，用 + 连接；为空表示无条件或默认配置 |
| value_kind | 取值来源方式：declared 文档直接给出 / measured 设备上实测 / derived 由其他取值推导 |
| bound | 取值性质：exact 恰好等于 / max 上限 / min 下限 / typical 典型值或标称值 |
| evidence | 采信程度：verified / partial / unverified |
| symbol | 源码或编译选项中的符号名，如 ASC_UB_SIZE |
| symbol_expr | 符号的取值表达式 |
| derivation | 推导型取值的算式 |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| source_table | 来源中的表名或章节名 |
| source_quote | 来源原文摘录 |
| notes | 备注：口径、推测依据或限制说明 |
| display | 按原文/常用单位渲染的可读取值，如 256 KiB、432 Tops |

### 通路（`path`）

#### `v_data_path`

v_data_path：数据通路清单。conditions 为空表示无条件成立；status 为 removed 的通路是 迁移到该架构时被删除的通路，保留下来用于回答“原来能走的通路现在还能不能走”。

涉及表：`data_path_condition`、`condition`、`data_path`、`npu_arch`、`component`、`pipeline`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| path_key | 稳定标识：<架构>-<源>-TO-<目的>[-<说明>] |
| src | 源组件 node_key |
| via | 途经组件 node_key，可为空 |
| dst | 目的组件 node_key |
| path_kind | 通路种类：intra_core 核内 / inter_core 核间 |
| pipeline | 流水线编码，如 PIPE_MTE1 |
| link_type | 中间介质或链路，如 SSBuffer、GM |
| direction | 方向：one_way 单向 / both_ways 双向 |
| status | 现状：supported 现存 / added 相对上一代新增 / inherited 沿用上一代基线 / conditional 有条件成立 / removed 已删除 |
| bandwidth | 搬运带宽，单位为字节/拍 |
| bandwidth_display | 带宽的可读写法，如 64 B/cycle |
| conditions | 生效条件编码，用 + 连接 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| source_quote | 来源原文摘录 |
| notes | 备注：口径、推测依据或限制说明 |

### 约束（`constraint`）

#### `v_component_constraint`

v_component_constraint：按组件列出约束，回答“用这个存储单元要注意什么”。

涉及表：`constraint_condition`、`condition`、`constraint_component`、`hardware_constraint`、`component`、`npu_arch`

| 列 | 说明 |
| --- | --- |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| component_key | 组件 node_key |
| role | 关系：applies_to 直接针对该组件 / affects 违反后波及该组件 |
| constraint_code | 约束编码 |
| title | 约束标题 |
| nature | 性质：hard 违反即出错或行为未定义 / soft 影响性能，建议遵守 / capacity 容量上限类说明 |
| severity | 严重程度：blocking 会导致结果错误、挂死或编译失败 / warning 影响性能 / info 仅作说明 |
| statement | 约束内容（原文） |
| recommendation | 解决方案建议（原文） |
| conditions | 约束生效条件编码，用 + 连接 |
| source_line | 来源文档中的行号（PDF 为页码） |

#### `v_constraint`

v_constraint：约束清单，已汇总涉及的组件、生效条件和受影响的接口。

涉及表：`constraint_component`、`component`、`constraint_condition`、`condition`、`constraint_api`、`hardware_constraint`、`npu_arch`、`constraint_category`、`data_path`、`spec_value`、`source_document`

| 列 | 说明 |
| --- | --- |
| constraint_id | 约束主键 |
| code | 约束编码 |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| category_code | 约束类别编码 |
| category_name | 约束类别名称 |
| category_label | 原文中的分类名，如 内存访问（GM） |
| title | 约束标题 |
| statement | 约束内容（原文） |
| recommendation | 解决方案建议（原文） |
| nature | 性质：hard 违反即出错或行为未定义 / soft 影响性能，建议遵守 / capacity 容量上限类说明 |
| severity | 严重程度：blocking 会导致结果错误、挂死或编译失败 / warning 影响性能 / info 仅作说明 |
| feature_code | 关联的特性编码 |
| data_path_key | 关联的数据通路 path_key |
| related_spec_key | 关联的规格 spec_key |
| components | 适用或波及的组件 node_key（波及项带“[波及]”前缀），分号分隔 |
| conditions | 生效条件编码，用 + 连接 |
| apis | 受影响接口及影响类型，如 DataCopy(removed)，分号分隔 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| source_quote | 来源原文摘录 |
| notes | 备注：口径、推测依据或限制说明 |

### 特性（`feature`）

#### `v_feature`

v_feature：各架构的特性支持情况，一行一个“架构 + 特性”。

涉及表：`arch_feature`、`npu_arch`、`feature`、`source_document`

| 列 | 说明 |
| --- | --- |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| feature_code | 特性编码 |
| feature_name | 特性名称 |
| description | 特性说明 |
| support | 支持情况：supported / unsupported / emulated |
| product_scope | 特性适用的产品范围（原文） |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |
| notes | 备注：口径、推测依据或限制说明 |

### 变更（`change`）

#### `v_change`

v_change：架构变更清单，已汇总受影响的接口。

涉及表：`arch_change_api`、`arch_change`、`npu_arch`、`source_document`

| 列 | 说明 |
| --- | --- |
| change_id | 变更记录主键 |
| change_key | 稳定标识 |
| from_arch | 变更前架构号 |
| to_arch | 变更后架构号 |
| area | 变更领域：move_unit 搬运 / compute_unit 计算 / storage_unit 存储 / sync 同步 / other 其他 |
| seq | 在原文表格中的顺序 |
| change | 变更内容（原文） |
| impact | 产生的影响（原文） |
| apis | 受影响的接口名，逗号分隔 |
| related_feature_code | 对应的特性编码 |
| related_path_key | 对应的数据通路标识 |
| related_constraint_code | 对应的约束编码 |
| evidence | 采信程度：verified / partial / unverified |
| source_key | 来源文档的稳定短标识；与 source_line 一起构成出处 |
| source_line | 来源文档中的行号（PDF 为页码） |

### 分歧（`caveat`）

#### `v_conflict`

v_conflict：文档分歧登记。

涉及表：`doc_conflict`、`npu_arch`、`source_document`、`spec_value`

| 列 | 说明 |
| --- | --- |
| conflict_id | 分歧记录主键 |
| code | 分歧编码 |
| npu_arch_id | 所属架构的整数主键 |
| arch_code | 架构号：1001 / 2002 / 2201 / 3002 / 3510 |
| topic | 争议点 |
| statement_a | 来源甲的说法 |
| source_a | 来源甲的 source_key |
| line_a | 来源甲中的行号（PDF 为页码） |
| statement_b | 来源乙的说法 |
| source_b | 来源乙的 source_key |
| line_b | 来源乙中的行号（PDF 为页码） |
| resolution | 模型采用哪种说法及理由 |
| related_spec_key | 相关规格的 spec_key |
| notes | 备注：口径、推测依据或限制说明 |

### 元数据（`meta`）

#### `v_coverage`

v_coverage：每个架构在各领域登记了多少条事实。数字为 0 的领域说明来源没有记载， 不代表该能力不存在。

涉及表：`component`、`spec_value`、`sku`、`product`、`product_series`、`instruction_queue`、`dtype_support`、`data_path`、`hardware_constraint`、`arch_feature`、`arch_change`、`doc_conflict`、`npu_arch`

| 列 | 说明 |
| --- | --- |
| arch_code | 架构号 |
| components | 组件数 |
| arch_specs | 组件级规格数 |
| product_specs | 型号级规格数 |
| binning_specs | 规格分档级规格数 |
| sku_count | 规格型号数 |
| queue_depths | 指令队列记录数 |
| dtype_rows | 数据类型支持记录数 |
| live_paths | 现存数据通路数 |
| removed_paths | 已删除数据通路数 |
| constraint_count | 硬件约束数 |
| feature_count | 特性记录数 |
| incoming_changes | 指向该架构的迁移变更数 |
| doc_conflicts | 文档分歧登记数 |

## 数据表与字段

### 来源（`provenance`）

#### `source_document`

来源登记。事实表的 source_id 都指向这里。核对一条事实时，先按 repo + commit_hash +
path（或 sha256）取到同一版文件，再按 source_line 找到原文。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| source_id | INTEGER | 主键 | 主键 |
| source_key | TEXT |  | 稳定短标识，如 devkit-arch-3510；数据文件用它引用来源 |
| title | TEXT |  | 文档标题 |
| publisher | TEXT |  | 发布方，如 Huawei、cann 社区 |
| tier | TEXT |  | 来源等级：official-doc 官方文档 / vendor-spec 厂商规格（白皮书）/ community-derived 社区按芯片配置整理 / knowledge-card 社区知识卡 |
| doc_kind | TEXT |  | 文档类型：arch-spec 架构说明 / hardware-constraints 硬件约束 / architecture-overview 基本架构 / migration-guide 迁移指南 / api-reference API 参考 / perf-appendix 性能附录 / facts-json 架构事实表 / arch-guide 架构指南 / platform-config 芯片配置汇总 / whitepaper 白皮书 / knowledge-card 知识卡 / compiler-target-table 编译器目标规格表 / opensource-doc 官方开源仓文档 |
| repo | TEXT |  | 托管仓库名，如 asc-devkit；非仓库来源为空 |
| path | TEXT |  | 仓库内路径或文件名 |
| url | TEXT |  | 固定到提交号的在线地址 |
| commit_hash | TEXT |  | 取数时固定的仓库提交号（40 位） |
| sha256 | TEXT |  | 取数文件的 SHA-256，用于确认本地副本与登记版本一致 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 文档主体描述的架构；跨架构文档为空 |
| product_scope | TEXT |  | 原文声明适用的产品范围 |
| retrieved_at | TEXT |  | 取数日期，格式 YYYY-MM-DD |
| notes | TEXT |  | 版本说明、注意事项 |

### 身份（`identity`）

#### `binning`

identity 域 · 规格分档（Binning）。
一颗芯片按完整规格设计，量产后经冗余设计衍生出多个规格版本；同一系列里，某条规格轴
上取值相同的一类叫一个档位。档位按规格轴分别建立（核数、内存容量、频率等），一个
SKU 在每条轴上归属一个档位，一个档位下可以有多个 SKU。档位固有的规格记在
spec_value 里，对象写本表的编码；厂商只公布到档位、没有对应到具体 SKU 的参数也记
在档位上。编码写成“系列简写-轴取值”，如 950pr-cube28、950pr-mem112、a2-cube24。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| binning_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 稳定标识，全局不重复，如 950pr-cube28 |
| series_id | INTEGER | 外键 → product_series | 所属产品系列 |
| axis | TEXT |  | 分档依据的规格轴：ai_core 核数 / memory 片上内存容量 / clock 主频 / cpu AI CPU 配置 / dvpp 媒体预处理配置 |
| name | TEXT |  | 显示名，如 28 个 Cube Core 档 |
| description | TEXT |  | 含义，包括相对完整规格少了什么 |
| evidence | TEXT |  | 采信程度，取值见文件头 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `npu_arch`

identity 域 · NPU 架构。
一个架构版本对应一套 AI Core 微结构（指令集、存储层次、数据通路）。产品、组件、
规格、约束都以它为根归类。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| npu_arch_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 架构版本号，即编译宏 __NPU_ARCH__ 的取值：1001 / 2002 / 2201 / 3002 / 3510 |
| name | TEXT |  | 文档中的正式名称，如 NPU架构版本3510 |
| dav_code | TEXT |  | 编译标识前缀，如 dav-c310 |
| enum_name | TEXT |  | 架构枚举名，写作 DAV_<架构号>，如 DAV_2201 |
| core_mode | TEXT |  | 核形态：coupled 耦合（Cube、Vector 同核部署，共用一个 Scalar）/ separated 分离（Cube Core 与 Vector Core 分核部署） |
| vector_arch | TEXT |  | Vector 侧的编程架构，如 Membase、Regbase+SIMT |
| description | TEXT |  | 一段话概括该架构 |
| evidence | TEXT |  | 采信程度，取值见文件头 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `product`

identity 域 · 芯片型号。
产品名是人读的机型名（Ascend910B1、Ascend950PR）。同一系列内的多个型号共用架构；
型号下面是规格分档（见 binning）和规格型号（见 sku）。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| product_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 芯片型号，如 Ascend950PR |
| series_id | INTEGER | 外键 → product_series | 所属产品系列 |
| unified_call_name | TEXT |  | 统一芯片调用名（小写），脚本与测试优先用它指代芯片 |
| enum_name | TEXT |  | SocVersion 枚举名，如 ASCEND910B1、ASCEND950PR_9599 |
| positioning | TEXT |  | 厂商对该型号的定位描述 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `product_series`

identity 域 · 产品系列。
一个系列共用同一个 SocVersion 字符串，对外有统一的定位（如 Atlas A2 训练/推理）。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| series_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 稳定短标识，如 atlas-a2 |
| name | TEXT |  | 文档中的系列名，如 Atlas A2训练/推理 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| soc_version | TEXT |  | 该系列芯片共用的 SocVersion 字符串，如 ASCEND910B |
| doc_label | TEXT |  | API 文档“产品支持情况”中使用的标签，如 950、A3、910b，用于检索文档 |
| workload | TEXT |  | 负载定位，如 训练、推理 |
| positioning | TEXT |  | 厂商对该系列的定位描述 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `sku`

identity 域 · 规格型号（SKU）。
对应运行环境 data/platform_config/<code>.ini 里登记的具体规格，也是 npu-smi info -t
soc_version、GetSocName() 报出来的名字，编译和查 platform_config 都按它。一个 SKU
在每条规格轴上归属一个规格分档（见 binning、sku_binning）。只在这个 SKU 上得到的
读数（实测值、该 SKU 配置文件的读数）记在 SKU 上；档位固有的规格记在档位上。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| sku_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 完整 SoC 版本号，即 platform_config 文件名，如 Ascend950PR_9589 |
| product_id | INTEGER | 外键 → product | 所属芯片型号 |
| form | TEXT |  | 产品形态，如 Server、PCIE |
| platform_config_sha | TEXT |  | 该 SKU 的 platform_config 文件 SHA-256 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `sku_binning`

identity 域 · 规格型号归属的规格分档。
SKU 与档位必须属于同一系列，一个 SKU 在同一条轴上只能归属一个档位。归属关系是事实，
带来源与采信程度；按编号规则推断出来的归属不写在这里，由查询时解析（见 sku_code_rule）。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| sku_id | INTEGER | 外键 → sku | 规格型号 |
| binning_id | INTEGER | 外键 → binning | 归属的规格分档 |
| evidence | TEXT |  | 采信程度，取值见文件头 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `sku_code_rule`

identity 域 · 规格型号编号规则。
厂商没有公开 SoC 版本号的编码说明。这里登记从官方编译器目标表归纳出来的位段含义，
用来解析没有登记的 SKU 名字。pattern 是整串匹配的正则表达式（Python re 语法），用
命名分组标出有含义的位段；位段取值对应的档位写在 sku_code_rule_segment。按规则解析
出来的归属是推断，回答里要说明并提示用 npu-smi 核实。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| rule_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 稳定标识，如 950pr-suffix |
| series_id | INTEGER | 外键 → product_series | 规则适用的产品系列 |
| pattern | TEXT |  | 整串匹配 SoC 版本号的正则表达式，命名分组即位段 |
| evidence | TEXT |  | 采信程度，取值见文件头 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `sku_code_rule_segment`

identity 域 · 编号规则的位段取值。
一个位段的一个取值对应一个档位；为空表示取值合法，但不指向任何档位。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| rule_id | INTEGER | 外键 → sku_code_rule | 所属规则 |
| segment | TEXT | 主键 | 位段名，即正则里命名分组的名字，如 core |
| value | TEXT | 主键 | 位段取值，区分大小写逐字比较 |
| binning_id | INTEGER | 外键 → binning | 该取值对应的规格分档；为空表示没有对应的档位 |
| evidence | TEXT |  | 采信程度，取值见文件头 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

### 拓扑（`topology`）

#### `component`

topology 域 · 组件实例。
每个架构一棵树：父节点由 parent_id 指向，node_key 是从架构根写下来的路径。
查某个存储单元时用 node_key 的最后一段过滤即可，例如 'L0C' 同时匹配
AI_CORE/AIC/L0C 与 AI_CORE/L0C。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| component_id | INTEGER | 主键 | 主键 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| component_type_id | INTEGER | 外键 → component_type | 组件类型 |
| parent_id | INTEGER | 外键 → component | 父节点；架构根为空 |
| node_key | TEXT |  | 从架构根节点 SYSTEM 的下一级开始的路径，用 / 分隔，如 AI_CORE/AIV/UB；根节点自身写作 SYSTEM |
| name | TEXT |  | 显示名，沿用架构文档的叫法 |
| instance_count | INTEGER |  | 相对父节点的实例数，如分离模式下 AI_CORE 下有 2 个 AIV；整芯片核数见规格表的 cube_core_count 等指标 |
| is_logical | INTEGER |  | 1 表示文档为说明归属而划分的逻辑节点，不是独立的物理单元 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `component_relation`

topology 域 · 组件之间的关系。
记录“谁用谁”这类静态关系，例如 Cube 计算单元访问 L0A/L0B/L0C。数据在单元之间的
流动方向不在这里，见 data_path。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| relation_id | INTEGER | 主键 | 主键 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| src_component_id | INTEGER | 外键 → component | 关系主体，如 Cube 计算单元 |
| relation_type | TEXT |  | 关系类型：shares_scalar 共用同一个 Scalar 调度单元 / accesses 读写对方的存储 / reads_from 从对方取操作数 |
| dst_component_id | INTEGER | 外键 → component | 关系客体 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `component_type`

topology 域 · 组件类型词表。
component 表里每个节点的类型。描述写给不熟悉硬件的读者：这个单元是做什么的。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| component_type_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 类型编码，与架构文档中的单元名一致，如 CUBE、L0C、MTE1 |
| name | TEXT |  | 显示名 |
| category | TEXT |  | 类别：system 整芯片 / core 核 / compute 计算单元 / memory 片上缓冲 / cache 缓存 / pipeline 搬运流水 / register_file 寄存器堆 / register 寄存器 / scheduler 调度器 / cpu 通用处理器 |
| description | TEXT |  | 这个单元的作用 |

### 词表（`vocabulary`）

#### `condition`

vocabulary 域 · 条件词表。
规格和约束在什么前提下成立。多枚条件之间是“且”。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| condition_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 条件编码 |
| name | TEXT |  | 显示名 |
| condition_type | TEXT |  | 条件类型：scope 统计口径（每核还是整芯片）/ programming_mode 编程模式 / compile_option 编译选项 / kernel_config 核函数内的开关 / scenario 使用场景（含预留用途）/ instruction 具体指令 / sync_mode 核间同步模式 / resource_range 资源数量区间 / access_pattern 访存方式 / data_format 数据格式（算力按格式分别给出时） |
| description | TEXT |  | 含义 |
| min_value | REAL |  | 区间型条件的下界（含） |
| max_value | REAL |  | 区间型条件的上界（含） |
| unit_id | INTEGER | 外键 → unit | 区间边界使用的单位 |
| data_type_id | INTEGER | 外键 → data_type | 条件涉及的数据类型 |

#### `data_type`

vocabulary 域 · 数据类型。
Ascend C 内置数据类型的静态属性。哪些架构、哪个计算单元支持某种类型，见 dtype_support。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| data_type_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | Ascend C 类型名，如 half、bfloat16_t、int8_t |
| name | TEXT |  | 通用叫法，如 FP16、BF16 |
| category | TEXT |  | 类别 |
| bit_width | INTEGER |  | 存储位宽；打包类型为整个存储单元的位宽 |
| element_bytes | INTEGER |  | 单个存储单元占用的字节数 |
| lanes | INTEGER |  | 一个存储单元打包了多少个值；非打包类型为空 |
| exponent_bits | INTEGER |  | 浮点类型的阶码位数 |
| mantissa_bits | INTEGER |  | 浮点类型的尾数位数 |
| shorthand | TEXT |  | 文档里的简写，如 S8、FP16 |
| description | TEXT |  | 说明 |

#### `metric`

vocabulary 域 · 指标词表。
规格表 spec_value 的“度量的是什么”。回答运行时怎么取值时看 runtime_query。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| metric_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 指标编码 |
| name | TEXT |  | 显示名 |
| unit_dimension_id | INTEGER | 外键 → unit_dimension | 取值的量纲；文本型指标为空 |
| description | TEXT |  | 含义与口径说明 |
| runtime_query | TEXT |  | 运行时取值的接口，如 GetCoreMemSize(CoreMemType::UB)；无法运行时获取的为空 |
| value_type | TEXT |  | 取值类型：numeric 数值 / text 文本 / boolean 布尔 |

#### `pipeline`

vocabulary 域 · 流水线。
指令队列和数据通路都用它标识由哪条流水负责搬运或计算。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| pipeline_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 流水线名，与 Ascend C 枚举一致，如 PIPE_MTE1 |
| name | TEXT |  | 显示名 |
| description | TEXT |  | 负责什么 |

#### `unit`

vocabulary 域 · 单位。
每个量纲有且只有一个 is_base = 1 的规范单位，规格表里存储的数值一律使用规范单位；
其余单位只用于显示和换算。存储容量按二进制换算（1 KB = 1024 B）。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| unit_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 单位符号，如 B、B/cycle、Hz |
| name | TEXT |  | 显示名 |
| unit_dimension_id | INTEGER | 外键 → unit_dimension | 所属量纲 |
| scale_to_base | REAL |  | 换算成规范单位的倍数；不可换算的为空 |
| is_base | INTEGER |  | 1 表示该量纲的规范单位 |
| aliases | TEXT |  | 其他写法，如 KiB、KB |

#### `unit_dimension`

vocabulary 域 · 量纲。每个指标属于一个量纲，量纲决定它能用哪些单位。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| unit_dimension_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 量纲编码 |
| name | TEXT |  | 显示名 |
| description | TEXT |  | 含义 |

### 规格（`spec`）

#### `dtype_support`

spec 域 · 数据类型支持矩阵。
回答“某个架构、某个计算单元能不能处理某种数据类型”，并记录按类型不同的计算
形状、相对算力等。scope = arch 的行是语言层面的类型支持（该架构的算子代码里能
不能用这个类型），scope = unit 的行是单元层面的支持。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| dtype_support_id | INTEGER | 主键 | 主键 |
| scope | TEXT |  | 记录层级：unit 计算或搬运单元 / arch 架构（语言层面） |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| component_id | INTEGER | 外键 → component | unit 层级对应的单元；arch 层级为空 |
| data_type_id | INTEGER | 外键 → data_type | 数据类型。compute 行是接口操作数的类型；以 HF32 计算时记为 hf32，表示把 FP32 操作数舍入成 HF32 再算 |
| paired_data_type_id | INTEGER | 外键 → data_type | 成对出现时的另一个类型：Cube 计算是第二个操作数的类型（int4、fp4、fp8 的两种子类型混算时与 data_type 不同），随路量化与反量化是输出类型 |
| role | TEXT |  | 用途：compute 参与计算 / load 搬入 / store 搬出 / quantize 随路量化 / dequantize 随路反量化 / channel_merge 通道合并 / channel_split 通道拆分 / relative_perf 相对算力说明 / language 语言层面可用 |
| support | TEXT |  | 支持情况：supported 支持 / unsupported 不支持 / emulated 由软件仿真实现 |
| matrix_m | INTEGER |  | Cube 每拍计算的 M 方向并行度 cube_m |
| matrix_k | INTEGER |  | Cube 每拍计算的 K 方向并行度 cube_k |
| matrix_n | INTEGER |  | Cube 每拍计算的 N 方向并行度 cube_n |
| k0 | INTEGER |  | L0 上 K 方向最小分形大小，决定 Mmad 对 K 的对齐粒度 |
| relative_kind | TEXT |  | relative_value 的含义：fraction 相对基准的比值 / speedup 相对基准的加速倍数 |
| relative_value | REAL |  | 相对取值，配合 relative_kind 与 baseline_data_type_id 读 |
| baseline_data_type_id | INTEGER | 外键 → data_type | 相对取值的基准类型 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| source_quote | TEXT |  | 原文摘录 |
| notes | TEXT |  | 备注 |

#### `instruction_queue`

spec 域 · 指令队列深度。
Scalar 向各流水发射的指令先进各自的指令队列排队。深度表示最多可缓存多少条待
执行指令，队列满时 Scalar 会被阻塞。depth 为空表示该核上没有这条指令队列。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| queue_id | INTEGER | 主键 | 主键 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| core_component_id | INTEGER | 外键 → component | 指令队列所在的核，如 AIC、AIV、AI_CORE |
| component_id | INTEGER | 外键 → component | 执行这些指令的单元，如 Vector 计算单元、MTE1 |
| pipeline_id | INTEGER | 外键 → pipeline | 对应的流水线 |
| depth | INTEGER |  | 队列深度（可缓存的指令条数）；为空表示该核上没有这条指令队列 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `spec_condition`

spec 域 · 规格的生效条件。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| spec_id | INTEGER | 外键 → spec_value | 规格 |
| condition_id | INTEGER | 外键 → condition | 生效条件 |

#### `spec_value`

spec 域 · 规格值。模型的中心事实表。
一行回答一个问题：“某个对象在某指标上等于多少”。对象有四种：
组件            架构级规格，例如“3510 的 UB 容量”；
芯片型号        对该型号各档位都成立的整芯片参数，例如“昇腾 950PR 合封 8 个内存模块”；
规格型号（SKU）  只在这个 SKU 上得到的整芯片参数，例如在该 SKU 上实测的带宽；
规格分档        档位固有的整芯片参数，例如“28 核档有 56 个 Vector Core”。
组件与 SKU 可以同时出现，表示“该架构的某个组件在这个 SKU 上实测或读回的数值”。
查某个 SKU 的规格时，按“SKU 自身的读数、所属档位、型号”的顺序取值，
query.py 的 specs --sku 会把三层一起给出。
数值、文本、布尔三种取值至少填一个；带条件的取值另在 spec_condition 里登记。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| spec_id | INTEGER | 主键 | 主键 |
| spec_key | TEXT |  | 稳定标识，建议写成 <对象>-<指标>[-<条件后缀>] |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构；由对象推导而来，冗余存放便于按架构过滤 |
| component_id | INTEGER | 外键 → component | 对象一：组件（架构级规格）；与 sku_id 同时出现表示在该 SKU 上观测到的组件规格 |
| product_id | INTEGER | 外键 → product | 对象二：芯片型号；不能与 sku_id 同时出现 |
| sku_id | INTEGER | 外键 → sku | 对象三：规格型号 |
| binning_id | INTEGER | 外键 → binning | 对象四：规格分档；取值适用于归属该档位的全部规格型号 |
| metric_id | INTEGER | 外键 → metric | 度量的指标 |
| value_numeric | REAL |  | 数值型取值，已换算成规范单位 |
| value_text | TEXT |  | 文本型取值，或原文写法 |
| value_boolean | INTEGER |  | 布尔型取值，0 为假、1 为真 |
| value_kind | TEXT |  | 取值来源方式：declared 文档直接给出 / measured 设备上实测 / derived 由其他取值推导 |
| bound | TEXT |  | 取值性质：exact 恰好等于 / max 上限 / min 下限 / typical 典型值或标称值 |
| unit_id | INTEGER | 外键 → unit | 数值单位：与指标同量纲，默认用规范单位；无法换算的计数单位（如 DataBlock）可以直接使用 |
| symbol | TEXT |  | 源码或编译选项中的符号名，如 ASC_UB_SIZE |
| symbol_expr | TEXT |  | 符号的取值表达式 |
| derivation | TEXT |  | 推导型取值的算式 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| source_table | TEXT |  | 来源中的表名或章节名 |
| source_quote | TEXT |  | 原文摘录，用于逐条复核 |
| notes | TEXT |  | 备注：口径、适用范围、与其他取值的关系 |

### 通路（`path`）

#### `data_path`

path 域 · 数据通路。
数据能在哪些存储单元之间直接搬运、由哪条流水负责、带宽多少。写代码时先在这里
确认通路存在，再选接口；status = removed 的通路在该架构上已被删除。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| data_path_id | INTEGER | 主键 | 主键 |
| path_key | TEXT |  | 稳定标识：<架构>-<源>-TO-<目的>[-<说明>] |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| src_component_id | INTEGER | 外键 → component | 源存储单元 |
| via_component_id | INTEGER | 外键 → component | 中间经过的单元；直连为空 |
| dst_component_id | INTEGER | 外键 → component | 目的存储单元 |
| path_kind | TEXT |  | 通路种类：intra_core 核内 / inter_core 核间 |
| pipeline_id | INTEGER | 外键 → pipeline | 负责搬运的流水线 |
| link_type | TEXT |  | 中间介质或链路，如 SSBuffer、GM |
| direction | TEXT |  | 方向：one_way 单向 / both_ways 双向 |
| status | TEXT |  | 现状：supported 现存 / added 相对上一代新增 / inherited 沿用上一代基线 / conditional 有条件成立 / removed 已删除 |
| bandwidth | REAL |  | 搬运带宽，单位为字节/拍 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| source_quote | TEXT |  | 原文摘录 |
| notes | TEXT |  | 备注：对应接口、使用限制 |

#### `data_path_condition`

path 域 · 数据通路的生效条件。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| data_path_id | INTEGER | 外键 → data_path | 数据通路 |
| condition_id | INTEGER | 外键 → condition | 生效条件 |

### 约束（`constraint`）

#### `constraint_api`

constraint 域 · 约束影响的接口。
api_symbol 写 Ascend C 的接口名。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| constraint_id | INTEGER | 外键 → hardware_constraint | 约束 |
| api_symbol | TEXT | 主键 | 接口名，如 LoadData、SetFlag |
| impact | TEXT |  | 影响：removed 该架构已删除 / unsupported 不支持 / restricted 部分场景不支持 / affected 行为或性能受影响 |
| note | TEXT |  | 具体影响说明 |

#### `constraint_category`

constraint 域 · 约束分类。
官方“硬件约束以及解决方案建议”表里的分类，加上架构说明正文中提炼的规则分类。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| category_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 分类编码 |
| name | TEXT |  | 显示名 |
| description | TEXT |  | 这一类约束关心什么 |

#### `constraint_component`

constraint 域 · 约束涉及的组件。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| constraint_id | INTEGER | 外键 → hardware_constraint | 约束 |
| component_id | INTEGER | 外键 → component | 涉及的组件 |
| role | TEXT |  | 关系：applies_to 约束直接针对该组件 / affects 违反后会波及该组件 |

#### `constraint_condition`

constraint 域 · 约束的生效条件。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| constraint_id | INTEGER | 外键 → hardware_constraint | 约束 |
| condition_id | INTEGER | 外键 → condition | 生效条件 |

#### `hardware_constraint`

constraint 域 · 硬件约束。
写算子时必须遵守或应当注意的硬件限制。statement 和 recommendation 尽量保留原文；
涉及的组件、条件、受影响的接口分别在三张关联表里。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| constraint_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 稳定标识：<架构>-<分类缩写>-<序号> |
| npu_arch_id | INTEGER | 外键 → npu_arch | 所属架构 |
| category_id | INTEGER | 外键 → constraint_category | 约束分类 |
| category_label | TEXT |  | 原文中的分类名，如 内存访问（GM） |
| title | TEXT |  | 一句话概括 |
| statement | TEXT |  | 约束内容（原文） |
| recommendation | TEXT |  | 解决方案建议（原文） |
| nature | TEXT |  | 性质：hard 违反即出错或行为未定义 / soft 影响性能，建议遵守 / capacity 容量上限类说明 |
| severity | TEXT |  | 严重程度：blocking 会导致结果错误、挂死或编译失败 / warning 影响性能 / info 仅作说明 |
| feature_code | TEXT | 外键 → feature | 关联的特性 |
| data_path_id | INTEGER | 外键 → data_path | 关联的数据通路 |
| related_spec_id | INTEGER | 外键 → spec_value | 关联的规格值，如容量上限、计数器上限 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| source_quote | TEXT |  | 原文摘录 |
| notes | TEXT |  | 备注 |

### 特性（`feature`）

#### `arch_feature`

feature 域 · 各架构的特性支持情况。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| npu_arch_id | INTEGER | 外键 → npu_arch | 架构 |
| feature_code | TEXT | 外键 → feature | 特性 |
| support | TEXT |  | 支持情况 |
| product_scope | TEXT |  | 仅部分产品具备时写明范围 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `feature`

feature 域 · 特性词表。
跨架构可比的能力点，用来快速回答“某架构有没有某能力”。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| code | TEXT | 主键 | 主键：特性编码 |
| name | TEXT |  | 显示名 |
| description | TEXT |  | 这个特性指什么 |

### 变更（`change`）

#### `arch_change`

change 域 · 架构变更清单。
从一个架构升级到另一个架构时改了什么、对代码有什么影响。迁移算子时按 area 逐项
核对，受影响的接口见 arch_change_api，对应的约束见 hardware_constraint。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| change_id | INTEGER | 主键 | 主键 |
| change_key | TEXT |  | 稳定标识 |
| from_arch_id | INTEGER | 外键 → npu_arch | 变更前的架构 |
| to_arch_id | INTEGER | 外键 → npu_arch | 变更后的架构 |
| area | TEXT |  | 变更领域：move_unit 搬运 / compute_unit 计算 / storage_unit 存储 / sync 同步 / other 其他 |
| seq | INTEGER |  | 在原文表格中的顺序 |
| change | TEXT |  | 变更内容（原文） |
| impact | TEXT |  | 产生的影响（原文） |
| related_feature_code | TEXT |  | 对应的特性编码 |
| related_path_key | TEXT |  | 对应的数据通路标识 |
| related_constraint_code | TEXT |  | 对应的约束编码 |
| evidence | TEXT |  | 采信程度 |
| source_id | INTEGER | 外键 → source_document | 来源 |
| source_line | INTEGER |  | 来源中的行号（PDF 为页码） |
| notes | TEXT |  | 备注 |

#### `arch_change_api`

change 域 · 架构变更影响的接口。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| change_id | INTEGER | 外键 → arch_change | 架构变更 |
| api_symbol | TEXT | 主键 | 接口名 |

### 分歧（`caveat`）

#### `doc_conflict`

caveat 域 · 文档分歧登记。
不同来源对同一事实说法不一致，或有数值无法复核时登记在这里。模型仍然选一个
取值写入事实表（见 related_spec_id 与 resolution），同时把分歧公开，避免读者把
有争议的数值当成定论。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| conflict_id | INTEGER | 主键 | 主键 |
| code | TEXT |  | 稳定标识 |
| npu_arch_id | INTEGER | 外键 → npu_arch | 涉及的架构；跨架构分歧为空 |
| topic | TEXT |  | 争议点 |
| statement_a | TEXT |  | 来源甲的说法 |
| source_a_id | INTEGER | 外键 → source_document | 来源甲 |
| line_a | INTEGER |  | 来源甲中的行号（PDF 为页码） |
| statement_b | TEXT |  | 来源乙的说法 |
| source_b_id | INTEGER | 外键 → source_document | 来源乙 |
| line_b | INTEGER |  | 来源乙中的行号（PDF 为页码） |
| resolution | TEXT |  | 模型采用哪种说法及理由 |
| related_spec_id | INTEGER | 外键 → spec_value | 模型保留的取值 |
| notes | TEXT |  | 备注 |

### 元数据（`meta`）

#### `data_dictionary`

meta 域 · 数据字典。构建时从 schema.sql 的注释生成，不要手工修改。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| table_name | TEXT | 主键 | 表名或视图名 |
| domain | TEXT |  | 所属领域，取值见文件头的“表的分组”；视图为 view |
| column_name | TEXT | 主键 | 字段名；表级说明的行为空串 |
| ordinal | INTEGER |  | 字段在表中的序号，从 1 开始；表级说明的行为 0 |
| comment | TEXT |  | 注释原文 |

#### `schema_meta`

meta 域 · 构建信息。键值对，记录模式版本、数据指纹、构建时间等。

| 字段 | 类型 | 键 | 说明 |
| --- | --- | --- | --- |
| key | TEXT | 主键 | 键 |
| value | TEXT |  | 值 |
