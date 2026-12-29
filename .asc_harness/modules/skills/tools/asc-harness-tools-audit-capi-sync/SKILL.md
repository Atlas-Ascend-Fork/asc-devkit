---
name: asc-harness-tools-audit-capi-sync
description: 在 Ascend 950PR/950DT 的 SIMD C API kernel 上检查 asc_sync_notify/wait 配对、核间 arrive/wait、异步搬运依赖和残留同步。用于上板前候选审计、挂起分诊及同步修改复核。
---

# 950 C API 同步审计

需要工作区时，使用用户为本次任务指定的绝对路径 `$ASC_WORKSPACE`。路径未明确时先询问用户。

从工作区根目录 `$ASC_WORKSPACE` 运行。选择正在验证的初版或实验快照，每个实际分派入口单独绑定场景，核间对端放在同一请求中。Python 3.10+，可在主机离线运行。

```bash
python3 .agents/skills/asc-harness-tools-audit-capi-sync/scripts/capi_sync_audit.py scan kernel.asc --entry add_kernel --target 950PR --candidate exp-18 --scene add-aiv --out .asc_harness/evidence/skills/asc-harness-tools-audit-capi-sync/exp-18/add-aiv/sync
```

| 用户意图 | 工作流 | 参数 |
|---|---|---|
| 检视候选或默认 | [全量审计](workflows/full-audit.md) | `--check all` |
| 只查配对 | [配对快查](workflows/pair-check.md) | `--check pair` |
| hang 或死等 | [死锁分诊](workflows/deadlock-triage.md) | `--check deadlock` |
| 重构后残留同步 | [残留检查](workflows/stale-sync.md) | `--check stale` |

先读 stdout 摘要，按 `report` 展开原始候选、行号、证据和覆盖缺口。默认 `shadow` 将潜在阻断标为 `would_decide=block`，实际决策为 `review`。在有已校准用例的任务中可显式启用 `--mode gate`。`block` 时保存反例并退回候选，`review` 时补上下文或带问题进入受控验证，`continue` 时执行原有 Golden 和 NPU 验证。非零进程码时记录失败和 stderr，保留原验证路径。

报告保留全部脚本候选。给出编号、源码行和可验证的最小修复 diff。索引或方向问题同时列出 producer、consumer、事件和覆盖关系。单独审计时由用户选择修复编号，RSI 迭代时按既有候选授权生成下一实验版本，保留本轮报告。修复后用相同场景重跑。事实依据与已知覆盖见[规则说明](references/rules.md)，机器输入输出见[调用契约](references/contract.md)。

`CAPI-SYNC-019` 会沿当前函数内的多层派生赋值追踪 block id，也会检查被 kernel 调用的模板或设备辅助函数。SIMT `VF_CALL`、循环调度变量和传入辅助函数的 GM 指针属于同一分块寻址链，只有确认 block-derived 值没有到达 GM 地址时才阻断。

## 交接契约

- 输入字段 源码（候选文件）、目标入口（函数名）
- 输出字段 规则命中（规则标识）、位置（文件行号）、覆盖范围（函数集合）
- 公共契约来源 目标 SDK 的 SIMD C API 同步规范
- 契约版本 随来源（目标 SDK 版本及审计规则修订号）

## 独立验收

- 输入 源码和目标入口。
- 交付 命中规则、位置与审计范围。
- 缺项 无法定位入口时说明未覆盖项。
- 边界 静态结果不代替上板结论。
