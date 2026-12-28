---
name: asc-harness-query-find-samples
description: 查找与目标算子计算语义相近的 Ascend C 样例。适用于编写算子初版时选取主模板，或性能优化时对比相似实现的变体，寻找优化方向。
---

# 查找算子样例与参考实现

需要工作区时，使用用户为本次任务指定的绝对路径 `$ASC_WORKSPACE`。路径未明确时先询问用户。

核对候选工程的 VF 构建契约可从工作区根运行 `python3 .agents/skills/asc-harness-query-find-samples/scripts/vf_preflight.py --project <候选工程> --output <报告路径> --strict --expect-vf`。预检不能代替目标构建。

先明确目标算子的计算模式、签名、dtype、布局、目标架构与 CANN/SDK 版本。实现初版时优先匹配完整功能、数值和状态语义。优化时结合实测瓶颈，寻找与当前实现机制不同的变体。

## 优先查本地样例索引

从工作区根目录直接读取 `.asc_harness/resources/samples/index.md`（切勿先 `cd` 进入 `.agents/skills/` 符号链接目录或按相对路径回退）。严禁先对样例源码做全库 grep；遇到字段含义、路径基准或同名字段的取值有疑问时，按文件名或字段名在 `.asc_harness/resources/samples/index/glossary.md` 中查对应小节（完整 L0–L4 遍历规则见 `.asc_harness/resources/samples/index/traversal.md`），随后回到当前步骤。

1. **L0 读地图**：读 `index.md` 与 `index/agent.json`（取 `fingerprint` 作为 `index_fingerprint`），核对目标架构、覆盖领域与排除边界并确定 family；若目标算子明显超出库覆盖范围，直接早停记录 `no_match` 与缺口，无需继续下钻。
2. **L1 筛候选**：优先直读 `index/families/<family>.json` 分片（一次获取 `dtypes`、`core_type`、`programming_models`、`profiles` 计数、`variants` 与 `card_sha256`，避免重复读冗余 `.md` 页），按需辅以 `index/patterns.md`、`index/graph.md` 或 `index/apis.md`（已知硬件 API、SIMT 或多卡通信原语时），最多保留 5 个候选。
3. **L2 读短卡**：读最多 3 个候选的 `SAMPLE_CARD.md`，比较适用条件、数据流与已知限制；若均不满足核心语义，在 L2 早停并记录 `no_match` 与缺口。
4. **L3 定点源码**：读 1 个主参考和最多 1 个辅参考的 `outline.json`（`capi-sample-outline/2`）。从 `files` 定位 Host、真值与验证入口，按目标 profile 查 `kernels` 的 `path`、CMake 目标 `target`、`variants`、`main_line`、`tiling_entries`、`vf_entries` 及 `entries`（结合 `line`、`launch` 与可选 `template_args`）定点读源码章节。路径相对样例目录。
5. **L4 核对契约**：回到 `sample.json`（含 `build.profiles` 唯一构建事实源）、`CMakeLists.txt`、`sample_runner.h`、`tests/validate.py`、`tests/golden.py`、Host 守卫和任务 spec 核对 ABI、dtype、layout、同步和 workspace。

记录实际读取的卡片、文件路径、入口符号和 profile。用 `index/agent.json` 的 `fingerprint` 记录 `index_fingerprint`，从对应 `index/families/<family>.json` 分片取得 `card_sha256`（L0 早停无匹配时记 N/A）。样例满足需求时跳过代码仓补查，继续分析选定参考。索引不可用、没有匹配样例或候选无法覆盖关键需求时，说明缺口并按下节补查。

## 按缺口查算子代码仓

1. 遵守任务材料边界。需要补查 `ops-*`、`cannbot-dsl` 等外部算子仓时，使用调用方提供的获准检出路径。
2. 查找 `ops-*` 仓中的 RegBase 实现时，**直接从工作区根目录 `$ASC_WORKSPACE` 读取** `ops-*` 算子地图 `.asc_harness/resources/samples/regbase-operators.md`（切勿先 `cd` 进入 `.agents/skills/` 符号链接目录或按相对路径回退）定位工程并打开源码，记录仓库提交和实际计算路径。新算子至少核对一个有 RegBase 证据的真实工程，改造已有向量函数（VF）可用匹配的设计摘录；区分可构建工程与参考片段，缺项时列出验证计划。
3. 按算子名、别名、注册入口和公开签名定位源码。无同名实现时，按算子族、共同计算、关键 API 或访存模式找相似实现。先看摘要和分派条件，再定点读对应的 Host、tiling、kernel、依赖和测试。DSL 候选核对生成器、wheel、目标版本、profile 和导出入口。
4. 记录仓库版本、路径、符号、哈希和实际阅读范围。区分仓库不可用与已检索但无匹配。

## 按用途选取参考

按场景比较 shape、dtype、layout、属性、状态和输出，说明共同计算、支持范围、缺失功能和所需适配。定位到实际执行的 Host、tiling 和 kernel 分支或对应的 DSL profile。

- **编写初版**时，选一个最接近正式契约且适配目标架构与 SDK 的实现作为主模板。辅助参考只用于补齐功能路径或核查关键正确性。没有合适主模板时说明依据，按契约独立实现。
- **性能优化**时，围绕实测瓶颈对比变体、当前实现和初版主模板，指出布局、分核、访存或流水的差异。说明哪项改动可能降低哪部分开销、成立条件和验证场景，计入转换、补充计算、同步和 workspace 成本，标明数值风险。

可用来源均未找到合适参考时，记录 `no_match`、已查候选和缺口。样例不能替代目标契约，性能收益需实测验证。

## 分析选定参考

沿目标场景的实际调用链阅读源码，给出可复用的部分、需要修改的位置和待验证的假设。

1. 从 Host 入口核对 ABI、参数约束和分派条件，跟踪 tiling 参数如何决定分核、分块与尾块处理。
2. 从输入搬运追踪到输出写回，核对数据流、片上布局、数值顺序、流水同步和 workspace 的大小与用途。
3. 对离散访存、随机 gather/scatter 等场景，可比较 SIMD、SIMT 和混合路线，核对索引边界、并发写入冲突、原子操作、确定性及精度。按同设备、同输入、正式口径逐场景重复配对测量，再决定采用或分派。

## 按需迁移选定参考

- **AscendC Basic API 等效迁移**。保留原算法、tiling、布局、指令语义和同步关系，逐项映射到目标 SIMD C API。存在疑问时，通过 `asc-harness-query-find-kernel-apis`（或 `$ASC_WORKSPACE/.asc_harness/resources/apis/access.py`）对读 `include/basic_api/`、`impl/basic_api/` 与目标接口声明及实现，结合示例、编译和设备验证。仅做等效映射且消除封装开销时，可将同口径不慢于原实现作为待验证预期。出现回退时核对生成代码、编译选项、版本、布局、同步和测量口径。

## 交接契约

- 输入字段 目标算子（名称与计算模式）、接口约束（签名与 dtype 以及输入输出布局）、目标环境（架构与 CANN 或 SDK 版本）、用途（初版主模板或优化变体）、实测瓶颈（优化时的热点及其证据位置）
- 输出字段 候选样例（样例 id 与 profile）、入口（文件路径与符号及行号）、适配差异（相对目标契约需要修改的位置）、索引指纹（`index/agent.json` 的 fingerprint）、卡片校验和（family 分片里的 card_sha256）、缺口（未匹配的候选与缺失的能力）
- 公共契约来源 工作区样例索引与样例卡，或获准算子代码仓中实际阅读的源码
- 契约版本 随来源（样例索引的 `index_fingerprint` 或代码仓提交号）

## 独立验收

- 输入 目标算子的计算模式、签名与 dtype、输入输出布局、目标架构与 CANN 或 SDK 版本，以及用途（初版主模板或优化变体）；可读的样例索引（`$ASC_WORKSPACE/.asc_harness/resources/samples/`）。补查代码仓时还需要获准的来源清单。
- 交付 选定参考的样例 id 与 profile、入口文件与行号、相对目标契约的适配差异、`index_fingerprint` 与 `card_sha256`；没有匹配时交付 `no_match` 记录、已查候选和缺口。
- 缺项 索引不可用、没有匹配样例或候选无法覆盖关键需求时，按获准来源补查代码仓；仓库不可用时写明不可用，不与“已检索但无匹配”混在一起。
- 边界 样例是参考实现，不替代目标契约；性能收益需要实测验证。本 Skill 不直接调用其他 Skill，接口声明核对由调用方安排。
