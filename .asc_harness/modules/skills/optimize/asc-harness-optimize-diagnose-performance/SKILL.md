---
name: asc-harness-optimize-diagnose-performance
description: 用已有 NPU profiling 或 npusim 数据分析算子为什么慢、瓶颈在哪里。按 4 步分层流水分析卡间、核间、核内瓶颈，提出 Tiling 或 Kernel 改动及同条件验证方案。
---

# 算子性能瓶颈与优化策略

本 Skill 只消费调用方已提供的 profiling 或仿真归档，执行 **4 步分层流水诊断**（不启动采集、不运行仿真、不直接改源码）。字段释义、硬件天花板、优化范式与接口约束均委托底层原子 Skill 查证。

## 底层能力调用约定

- **只读指标释义**：真机归档调用 [真机性能采集](skill:asc-harness-tools-profile-npu) 核对表头、单位与统计口径（禁止发起新采集）；仿真归档调用 [NPU 仿真分析](skill:asc-harness-tools-simulate-npu) 核对仿真字段。
- **硬件理论上限**：调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`，含 `throughput` 核内指令吞吐与端口参数）与 [Roofline 与分片计算](skill:asc-harness-tools-compute-roofline) 核算理论下界。
- **优化策略与诊断专题**：瓶颈定界后调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，按 bound 类型、`topics --family diagnosis` 或 `topics --family <算子族>` 检索诊断手册与单核优化技巧卡）；950 SIMD C API 存在疑似冗余或漏配同步时可辅以 [C API 同步审计](skill:asc-harness-tools-audit-capi-sync) 核查。
- **接口限制核对**：调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）确认目标架构是否支持候选融合/搬运指令（RegBase VF 仅限 arch35 / DAV_3510）。

## 四步分层流水诊断

| 步骤 | 名称 | 适用条件 | 核心交付 |
| --- | --- | --- | --- |
| **Step 1** | Tiling 基线核对 | 所有算子 | 核对实际分核/分块、Roofline 理论下界与实测差距 |
| **Step 2** | 卡间流水分析 | 通信类算子（含纯集合通信与 MC²，非通信类跳过） | 通算重叠演算、通信/计算隔离 `T_comm`/`T_compute`/R 值与 Tiling 修正 |
| **Step 3** | 核间流水分析 | 涉及跨核同步/汇合的算子（无跨核同步跳过） | 核间负载不均、跨核同步开销与分块/归约修正建议 |
| **Step 4** | 单核流水分析 | 所有算子 | 枚举并逐项排除四类 Bound（Scalar / 访存 / Vec / 无 Bound），结合 `wikis.v1` 给出单核优化策略与 Tiling 修正 |

## 证据纪律

- Step 2/3/4 均为独立步骤，不得合并；不适用步骤明确标明跳过原因。
- MC² 算子进入 Step 2 前须已具备 `TilingData` 与隔离测试证据，缺失则返回待补采清单。
- 仅凭聚合 profiling 不得臆断单次同步独立耗时；每项候选改动须附同设备同输入对照验证方案。

## 交接契约

- 输入字段 目标（算子与用例）、指标（数值和单位）、采集协议（统计范围与归档路径）
- 输出字段 瓶颈假设（受影响环节与 Bound 判定）、证据（原始记录位置）、复验建议（候选改动与对照条件）
- 指标说明来源 真机性能采集 Skill 返回的字段说明（`profile-metrics.v1`）
- 工具版本 随来源（归档记录的工具版本和协议修订号）

## 独立验收

- 输入 指定算子用例的已有 profiling/仿真归档与采集协议。
- 交付 完整 4 步判定结论（含跳过说明）、带指标出处的瓶颈证据及对照复验方案。
- 缺项 关键指标缺失时逐项列出待补采清单并停止相关归因。
- 边界 不启动采集、仿真或修改算子源码。
