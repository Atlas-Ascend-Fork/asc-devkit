---
name: asc-harness-tools-compute-roofline
description: 原子工具技能：执行纯 JSON 输入的 DAV_3510 SIMD/SIMT/混合 Roofline 理论时延与瓶颈计算，以及小形状递推前缀重放分片工作量估算。不内置硬件表，不直接读取 SQLite。
---

# Roofline 与分片工作量计算引擎（`tools-compute-roofline`）

本 Skill 是 `ToolUse` 层原子计算引擎，提供两类纯离线确定性计算能力：
1. **SIMD / SIMT / 混合 Roofline 估算（`scripts/perf.py`）**：基于调用方传入的硬件规格与指令吞吐公开 JSON（来自 `find-hardware-facts` 的 `--format json` 导出）及显式外存带宽假设，解释 `<op>_flow.json` 与 `<op>_cases.json`，产出逐流水耗时、理论下界、瓶颈判定与未建模项清单。
2. **递推前缀重放分片估算（`scripts/plan_replay.py`）**：给定步数、独立条带数、切分片数与单步成本单位，枚举并比较不切、末片写终态与独立块写终态的最重块成本及重复更新量。

本包不内置硬件规格表、不直接连接 `hardware_bundle` SQLite、不调用其他 Skill。

## 常用命令（直接从工作区根目录运行，无需 `cd`）

```bash
# 1. Roofline 理论估算（消费 find-hardware-facts 导出的公开 JSON + 显式 GM 带宽）
#    --op 可传内置样例名（add / softmax / simt_math / simd_simt_hybrid）或任意自定义 <op>_flow.json 路径
python3 .agents/skills/asc-harness-tools-compute-roofline/scripts/perf.py \
  --op add \
  --cases .agents/skills/asc-harness-tools-compute-roofline/references/examples/add_cases.json \
  --identity-json identity_3510.json \
  --specs-json specs_3510.json \
  --throughput-json throughput_3510.json \
  --gm-bw-tbps 1.5 --fixed-overhead-us 1.58 --show-case

# 也支持合并传入 --facts-json facts_3510.json（格式 {"identity":..., "specs":..., "throughput":...}）
# 或调用方外存标定档案 --hardware-json profile.json；--fixed-overhead-us 按 max(body, floor) 生效。

# 2. 小形状递推前缀重放分片成本估算
python3 .agents/skills/asc-harness-tools-compute-roofline/scripts/plan_replay.py \
  --steps 17 --stripes 6 --parts 3 --update 1 --emit 3 --store 2
```

## 字段与模型参考

- 计算流与性能用例字段契约见 [计算流与用例契约](references/perf-case-schema.md)，内置 4 个跨模式样板位于 `references/examples/`。
- SIMT 与 SIMD+SIMT 混合调度假设及 UB 分区边界见 [SIMT 与混合模型](references/simt-hybrid-model.md)。

## 交接契约

- 输入字段 硬件事实快照（identity 与 specs 与 throughput 公开 JSON）、计算流与用例（flow 与 cases JSON 或递推分片参数）、外存带宽假设（显式 GM 带宽或标定档案）
- 输出字段 理论估算表（逐 case 流水耗时与理论下界及瓶颈分类）、分片方案表（候选切点与最重块成本）、未建模清单（显式假设与缺失覆盖项）
- 公共契约来源 references/perf-case-schema.md 与 facts.v1 公开 JSON 输出格式
- 契约版本 v1

## 独立验收

- 输入 合法的公开硬件 JSON、计算流与用例（或分片参数）及显式外存带宽假设。
- 交付 逐 case 的理论时延、瓶颈归因、显式假设与未建模清单，或可复现的分片方案对比。
- 缺项 缺少硬件事实 JSON、缺少外存带宽假设或指令吞吐未收录时显式报错，不得使用隐藏默认值。
- 边界 仅执行离线数学模型计算，不查询外部知识库、不启动真机采集或仿真、不修改算子源码。
