---
name: asc-harness-tools-profile-npu
description: 支持只读查询已有真机归档的字段含义和统计范围。在真实 NPU 上使用 msprof 或单算子工具 msprof op / msopprof 采集可比较耗时、加速比和深度指标。适用于上板计时、基线与候选的同卡交错配对、执行顺序偏差分析、批量用例采集及归档。
---

# 真机性能采集与比较

## 只读指标查询

只读取给定归档的表头、样本和采集记录，返回列名、单位、分母、统计范围、预热处理及出处。无法确认时保留原值并列出缺项。到此返回，不连接设备、启动采集或改写归档。

## 确认环境与采集路径

使用用户指定的工作区 `$ASC_WORKSPACE`。上板前确认目标算子、用例、执行端、CANN 路径、工作目录、设备和输出目录，向执行端同步工程。若明确要求 npu-compute，按 `$ASC_TOOLS_ROOT/skills/tool-npu-compute/SKILL.md` 执行，已有报告只做离线分析。

MC² 多 rank 的 fork 程序只使用 `msprof`，禁止使用 `msprof op`。其他任务先探测工具可用性（`command -v msopprof` 和 `command -v msprof`），不得凭固定偏好选路。

1. 外部输入显式指定工具时按指定路径执行。调用方已作选择时，本 skill 不解析其业务约束，也不覆盖其选择。
2. 只有 msopprof 可用时调用 `msopprof`。
3. 只有 msprof 可用时调用 `msprof`。
4. 两者都可用且未指定时，向用户确认，或遵循项目既有约定。
5. 两者都不可用时停止，报告 CANN / ASCEND_HOME 环境问题。

## 执行采集

以下路径相对本 Skill 目录。按任务选择一条路径，执行前通过工具帮助核对参数。

- **msprof application 计时**。按 torch 自定义绑定或 aclnn 选择 `assets/app_runner/torch/torch_app_runner.py` 或 `assets/app_runner/aclnn/`，适配目标调用。用 `scripts/install_compiled_warmup.py` 准备后备源码。运行 `scripts/collect_perf_application.py`，传入用例、预热探测与构建命令、应用命令及输出目录。先探测 ArgMax（目标为 ArgMax 时用 Max），失败再构建后备预热算子，均失败则停止。每例执行 10 组相邻预热与目标调用，取各组完整目标序列总耗时的中位数。核对身份、频率、launch 映射和波动。环境不稳定且允许单算子采集时回落到 `msprof op`，记录原因，分开统计。
- **msprof 深度采集与对比**。用 `scripts/msprof_profile_run.sh` 采集，按需选择 `--compare`、`--quick` 或 `--batch`。对比时核对 `model.py` 基线和 `model_new_ascendc.py` 中的 `ModelNew` 目标，确认实际用例来源。需保留原始 PROF 目录时在对比或快速模式传 `--keep-prof`。用 `scripts/msprof_perf_summary.py` 汇总。
- **单算子采集**。用 `msprof op` 或 `msopprof` 采集目标 kernel，以 `scripts/perf_summary.py` 处理单算子归档，遵循该工具的采样协议。

## 核验与交付

逐例核对目标、完整调用范围和样本数。同卡交错对照用 `scripts/compare_paired_timings.py` 分析配对差值、执行顺序和波动。需要派生指标时用 `scripts/compute_efficiency.py`，同时保留原始字段。

交付原始证据路径、版本、协议、单位和汇总结果。对比任务交付 `performance.json` 和报告。瓶颈分析交回调用方。用户要求可视化时交付归档供独立报告入口使用，已有 `collection_manifest.json` 时只重绘。

## 交接契约

- 输入字段 目标（算子与用例）、采集协议（统计范围）
- 输出字段 目标（算子与用例）、指标（数值和单位）、采集协议（统计范围）、证据（原始归档位置）
- 指标说明来源 原始归档表头与对应版本的采集工具输出
- 工具版本 随来源（归档记录的工具版本和协议修订号）

## 独立验收

- 输入 指定算子、用例及采集协议。
- 交付 带单位、目标和来源的原始指标。
- 缺项 指定目标不存在时停止汇总。
- 边界 多目标未指定时要求消歧。
