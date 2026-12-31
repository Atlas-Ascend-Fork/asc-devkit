# 专业技能

本目录保存 `asc-devkit/.asc_harness` 承载的 Ascend C 算子开发专业技能（SDK 原子 Query、ToolUse 与轻量化上层方法论 Skills），不依赖 `asc-harness` CLI。`hardware_bundle` 与 `wiki_bundle` 对应的 2 个原子 Query Skill（`asc-harness-query-find-hardware-facts`、`asc-harness-query-find-wikis`）分别由 `cannbot-knowledge/knowledge/common/hardware_bundle/skills/` 与 `cannbot-knowledge/knowledge/ops/ascendc/wiki_bundle/skills/` 唯一提供，详见 [两仓分工与准入规范](../../PROVIDER.md)。

| 目录 | 职责 |
| --- | --- |
| [query](query/) | 本仓仅保留 SDK 侧 2 个原子 Query（`find-kernel-apis`、`find-samples`）；硬件事实与精品知识 Query 由 `cannbot-knowledge/{hardware_bundle,wiki_bundle}` 提供 |
| [tools](tools/) | 8 个原子工具调用与确定性引擎（`audit-capi-sync`、`check-npu`、`compute-roofline`、`disassemble-device-code`、`generate-msopprof-report`、`profile-npu`、`simulate-npu`、`verify-precision`） |
| [design](design/) | 3 个纯薄设计方法论 Skill（`estimate-performance`、`plan-simt-kernel`、`plan-tiling`） |
| [debug](debug/) | 3 个纯薄调试方法论 Skill（`diagnose-precision`、`diagnose-runtime-fault`、`diagnose-compile-fault`） |
| [optimize](optimize/) | 6 个纯薄优化方法论 Skill（`diagnose-performance`、`overlap-data-transfers`、`specialize-kernel-constants`、`tune-loop-unrolling`、`tune-small-shape-tiling`、`tune-vf-boundaries`） |
| [test](test/) | 1 个纯薄泛化测试方法论 Skill（`validate-operator`，已去除特定评测平台耦合） |

## 准入规范与自动门禁

- **共享准入规范**：[contracts/skill-spec.json](../../contracts/skill-spec.json)（与 `cannbot-knowledge/knowledge/common/skill-spec.json` 保持 SHA-256 严格一致，双 Bundle 共用该单一文件）。
- **命名与内容**：`asc-harness-<分类>-<动词>-<宾语…>`（禁介词/停用词、内置离线动词表校验）、Frontmatter 合法、单向 `Upper → Base`（统一使用 `skill:<id>` 逻辑 URI）、必填 `## 交接契约` 与 `## 独立验收`、上层 `SKILL.md <= 100 行` 且严禁嵌入 `references/`、`scripts/`、`workflows/`、`patterns/`、业务知识、硬件常量、静态 `catalog.json` 及非 `query/` 的 SQLite 直连。
- **运行门禁**：
  ```bash
  # 单仓 PR 准入检查（离线秒级）
  python3 .asc_harness/scripts/check_layering.py --json

  # 两仓跨仓集成与规范一致检查
  python3 .asc_harness/scripts/check_layering.py --cannbot-knowledge /path/to/cannbot-knowledge --json
  ```

## 两层分类和调用

| 层级 | 分类 | 归属仓 | 包含的 Skill |
| --- | --- | --- | --- |
| 底层必装 | `query` (SDK) | `asc-devkit` | `find-kernel-apis`、`find-samples` |
| 底层必装 | `query` (知识/事实) | `cannbot-knowledge/{hardware_bundle,wiki_bundle}` | `find-hardware-facts`、`find-wikis` |
| 底层必装 | `tools` | `asc-devkit` | `audit-capi-sync`、`check-npu`、`compute-roofline`、`disassemble-device-code`、`generate-msopprof-report`、`profile-npu`、`simulate-npu`、`verify-precision` |
| 上层可选 | `design` | `asc-devkit` | `estimate-performance`、`plan-simt-kernel`、`plan-tiling` |
| 上层可选 | `debug` | `asc-devkit` | `diagnose-precision`、`diagnose-runtime-fault`、`diagnose-compile-fault` |
| 上层可选 | `optimize` | `asc-devkit` | `diagnose-performance`、`overlap-data-transfers`、`specialize-kernel-constants`、`tune-loop-unrolling`、`tune-small-shape-tiling`、`tune-vf-boundaries` |
| 上层可选 | `test` | `asc-devkit` | `validate-operator` |

表中省略了各入口共有的 `asc-harness-<分类>-` 前缀。

**跨包只调用公开入口。** 跨仓或跨包调用统一使用逻辑 URI `skill:<skill-id>`（例如 `[硬件事实查询](skill:asc-harness-query-find-hardware-facts)`、`[精品知识查询](skill:asc-harness-query-find-wikis)`），禁止访问他包内部 `references/` 或 `scripts/`。

**层内独立，只允许上层调用底层。** 同层 Skill 即使属于同一分类也不能直接调用；底层 Query/ToolUse 严格原子化，禁止反向调用上层或同层互调。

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

按[初始化说明](../../README.md)使用用户指定的工作区。需要工作区路径时，若用户尚未指定，先询问用户，不预设目录名。将本次选择的绝对路径导出为 `ASC_WORKSPACE`，执行 `cd "$ASC_WORKSPACE"` 后运行工作区命令。源码仓中的 `.asc_harness/modules/<模块>` 对应共享目录 `${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/<模块>`，工作区同样统一通过 `.asc_harness/modules/<模块>`（附 `.asc_harness/resources -> modules` 兼容链接）读取同一份资料。运行脚本使用 `.agents/skills/<技能名>/scripts/`（兼容 `.agent/skills/<技能名>/scripts/`），技能名之前不加分类。以下路径均以工作区为基准。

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
