# 专业技能

本目录独立保存 Ascend C 算子开发专业技能及其脚本、参考和模板，位于 `.asc_harness/modules/skills/`，不依赖 `asc-harness` CLI。950 SIMD C API 候选使用 [asc-harness-optimize-audit-capi-sync](optimize/asc-harness-optimize-audit-capi-sync/SKILL.md) 检查同步。

| 目录 | 职责 |
| --- | --- |
| [debug](debug/) | 精度调试 |
| [design](design/) | 预留占位目录（SIMT 核函数与 Tiling 规划，待按需补充） |
| [optimize](optimize/) | 同步审计、性能瓶颈诊断和循环展开 |
| [query](query/) | 硬件事实、Kernel API、算子样例与 Wiki 查询（含优化范式、精度标准） |
| [tools](tools/) | 采集、报告、反汇编 |

## 按问题选择优化技能

| 问题 | 按需加载 |
| --- | --- |
| 编译器没有按预期展开，或展开后退化 | [循环展开调优](optimize/asc-harness-optimize-tune-loop-unrolling/SKILL.md) |
| 同板多轮计时波动或执行顺序影响结论 | [真机采集与配对测试](tools/asc-harness-tools-profile-npu/SKILL.md) |

排查具体问题、某个做法的适用条件或反例时，按症状查阅 [wikis 知识卡](../wikis/README.md)，检索和逐层翻阅的入口是 [asc-harness-query-find-wikis](query/asc-harness-query-find-wikis/SKILL.md)。卡片保留适用条件、反例和复测方法。

## 规范

- 目录：技能放在 `debug`、`design`（预留占位）、`optimize`、`query`、`tools` 分类下，不顶层散放技能。
- 命名：保留 `asc-harness-<分类>-<动词>-...` 命名规范（分类后为“动词 + 宾语”，至少两段，宾语集合用复数，如 `find-kernel-apis`、`find-samples`）。
- 内容：包内资料只由本包维护并读取。
- 独立性：Skill 的脚本通过自身目录和调用方传入的参数独立工作，不依赖 `asc-harness` CLI 或特定上层编排实现。环境、源码根目录、输入和输出目录由调用方传入或按仓内布局自动定位。
- 调用适配：调用方可以组合多个 Skill，Skill 不反向依赖某个具体调用方。Skill 的基础示例均直接调用包内脚本。
- 入口：`SKILL.md` 是唯一入口，`description` 写清触发场景；脚本、参考、模板和评测数据随技能目录维护。

## 两层分类和调用

| 层级 | 分类 | 数量 | 包含的 Skill |
| --- | --- | --- | --- |
| 底层基础 | `query` | 4 | `find-hardware-facts`、`find-kernel-apis`、`find-samples`、`find-wikis` |
| 底层基础 | `tools` | 3 | `disassemble-device-code`、`generate-msopprof-report`、`profile-npu` |
| 上层专题 | `debug` | 1 | `diagnose-precision` |
| 上层专题 | `optimize` | 3 | `audit-capi-sync`、`diagnose-performance`、`tune-loop-unrolling` |

表中省略了各入口共有的 `asc-harness-<分类>-` 前缀。

**用户用自然语言描述任务。** 用户无需知道 Skill 名称、安装分类或链接格式。Agent 根据用户目标、已有材料和操作限制，在当前可用的 Skill 中结合 `name` 和 `description` 选择入口。目标不清时先澄清影响决策的信息，例如是否允许上板。用户要求多个任务时，Agent 可以分别选择入口并传递结果，同层独立仍然成立。

**让名称和描述便于 Agent 区分相邻能力。** 名称用具体的动作和对象表达职责，例如 `profile-npu` 负责采集，`diagnose-performance` 负责诊断。描述用用户常说的话写出适用场景、所需证据和交付物。只看到“性能”一词还无法判断用户需要哪种能力。

**跨包只调用公开入口。** 从当前 Markdown 文件所在目录写到目标包 `SKILL.md` 的相对路径。例如，在上层 Skill 的 `SKILL.md` 中写 `[C API 与类型来源](../../query/asc-harness-query-find-kernel-apis/SKILL.md)`。上层传入芯片、版本和接口名，底层返回接口签名、限制和依据。调用方不得直接访问其他包的内部资料或脚本。

**层内独立，只允许上层调用底层。** 同层 Skill 即使属于同一分类也不能直接调用。调用方负责组合结果，已有数据满足要求时可以直接使用。缺少必要输入时，列出缺项并返回调用方。

优化范式查询提供候选策略和适用条件。性能诊断可分别调用优化范式查询和 Kernel API 查询，再结合接口限制筛选策略。

### 迁移跨包资料链接

先判断原文依赖的内容，再修改具体使用位置。保留原有技术判断、适用条件和缺失处理。

| 原来需要什么 | 迁移方式 |
| --- | --- |
| 上层需要底层的专业判断 | 在使用处标出公开 Skill，写清查询条件和如何使用返回值。例如按芯片、版本、接口名和 dtype 核对搬运约束。 |
| 公共事实或字段定义 | 按版本查 SDK、知识库或采集协议。记录出处，查不到时说明哪些结论无法成立。 |
| 同层或上层已经产生的结果 | 由调用方传入目标、版本和必要字段。缺项只暂停依赖这些字段的判断。 |
| 其他包的脚本、目录或报告章节 | 改用公开输入输出契约，按实际归档定位证据。不能为读取字段说明而启动采集。 |
| 本包维护的规则和操作步骤 | 保留包内相对链接，随包分发。 |

## 契约统一，生产消费解耦

公共契约由外部公共组件维护和发布。需要交接时，`query` 和 `tools` 分别通过当前环境提供的知识库、Wiki 或其他公共查询入口，按数据类型和适用版本查找定义。两者互不调用。交接时注明所用契约的来源、版本或修订标识，消费方据此核对字段含义。若无法确认定义，保留原始证据，说明哪些判断暂时无法完成。

本目录不维护契约副本，不约定外部服务的路径或接口，也不随 Skill 安装、同步或分发公共契约。

每个分类目录下的受管 `SKILL.md` 在正文中写一个 `## 交接契约` 小节，四行各出现一次。性能诊断和真机采集暂用“指标说明来源”和“工具版本”替代“公共契约来源”和“契约版本”。性能诊断可向真机采集 Skill 只读查询采集字段，仿真字段按调用方提供的归档和工具版本核对。下面以真机采集为例。

```markdown
## 交接契约

- 输入字段 目标（算子与用例）、采集协议（统计范围）
- 输出字段 目标（算子与用例）、指标（数值和单位）、采集协议（统计范围）、证据（原始归档位置）
- 指标说明来源 本包 msprof 归档与单算子 CSV 字段说明
- 工具版本 随来源（归档记录的工具版本和协议修订号）
```

1. **输入输出契约完整性。** 每个方向至少列一项，按 `字段名（说明）` 书写，说明可写类型、单位或含义。字段之间用顿号分隔，同一方向不重复。这里描述交接所需的信息，不要求改名或改写已有文件。
2. **公共契约来源与版本声明。** 写出所依据的规范或资料名称。固定版本可写 `v1.2`。由外部资源确定版本时，写 `随来源（修订标识的取值位置）`，执行时再记录实际版本。空值、`TODO` 和 `latest` 不能作为有效声明。

`skills check`、安装检出校验和分类打包共用这两项检查。代码块中的样例不能替代正文声明。旧版顶层入口保留迁移兼容，移入分类目录后执行检查。检查器不访问外部知识源，不验证资料真实性、实际字段兼容性或替换后结果。

## 算子工作区路径

按[初始化说明](../../README.md)使用用户指定的工作区。需要工作区路径时，若用户尚未指定，先询问用户，不预设目录名。将本次选择的绝对路径导出为 `ASC_WORKSPACE`，执行 `cd "$ASC_WORKSPACE"` 后运行工作区命令。源码仓中的 `.asc_harness/modules/<模块>` 对应共享目录 `${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/<模块>`，工作区通过 `.asc_harness/resources/<模块>` 读取同一份资料。运行脚本使用 `.agent/skills/<技能名>/scripts/`，技能名之前不加分类。以下路径均以工作区为基准。

- 依赖源码位于 `.asc_harness/repos/<仓库名>/<完整提交号>/`，对应 `${ASC_HARNESS_SHARED:-$HOME/asc_harness}/repos/<仓库名>/worktrees/<完整提交号>/`。
- 证据按调用方指定的位置归档。例如，可将本次任务的输出放在 `$ASC_WORKSPACE/.asc_harness/evidence/skills/<技能名>/<任务标识>/`，由实际采集或测试命令按需创建。远端执行时使用执行端可访问的路径。

需要查阅 `asc-tools` 时优先使用调用方提供的 `ASC_TOOLS_ROOT`。未设置时，用 `ls "$ASC_WORKSPACE/.asc_harness/repos/asc-tools/"` 查看可用提交，按任务版本选择完整提交号。以下示例中的 `<完整提交号>` 需替换为实际目录名。

```sh
export ASC_TOOLS_ROOT="$ASC_WORKSPACE/.asc_harness/repos/asc-tools/<完整提交号>"
git -C "$ASC_TOOLS_ROOT" rev-parse HEAD
```

核对输出与所选提交号一致，并确认所需的 `skills/<工具名>/SKILL.md` 或源码文件存在。缺少时记录版本和缺失路径。该变量用于定位源码，采集仍使用执行端安装的工具。

## 原子正交与独立验收

本目录按 `.asc_harness/modules/skills/<分类>/<包名>/` 组织，每个 Skill 可独立使用与验收。

每个入口写一个 `## 独立验收` 小节，以 `- 输入`、`- 交付`、`- 缺项`、`- 边界` 分别说明必需材料、可核对产物、缺失处理和禁止行为。测试时分开核对执行状态和业务判定。离线命令只读输入，使用独立输出目录。报告流水线必须显式指定模式，重绘使用 `--mode visualize --input COLLECTION --output NEW_REPORT`。

执行需要上板或访问外部源码仓（如 `asc-tools`）的技能时，按调用方显式提供的目标执行环境与路径（例如 `ASC_TOOLS_ROOT`）运行工具并归档证据。
