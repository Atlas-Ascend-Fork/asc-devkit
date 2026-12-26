---
name: asc-harness-design-estimate-performance
description: 从算子设计或计算流估算 Ascend950 / DAV_3510 上 SIMD、SIMT 及 SIMD+SIMT 混合算子的理论性能上限、瓶颈与目标时延，用于设计期方案比较和性能目标制定；不覆盖 Cube 或 Cube-Vector 混合算子。
---

# Ascend C 算子理论性能估算

本 Skill 仅定义 Ascend 950 / `DAV_3510` 上纯 AIV SIMD（RegBase）、SIMT 及 SIMD+SIMT 混合算子的设计期性能估算步骤；硬件规格与核内吞吐查询、API 核验、知识检索及 Roofline 数值计算全部委托给底层原子 Skill。**不覆盖** Cube / Cube-Vector 混合算子，也不内置任何硬件常量或外存带宽默认值。

## 底层能力调用约定

- **片上硬件规格与核内吞吐**：调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`）以 `--format json` 导出 DAV_3510 的 `identity`、`specs` 与 `throughput` 公开快照。
- **接口与数据类型核对**：调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）核验候选计算流中的 RegBase/SIMT API 存在性与 dtype 支持，未知指令或高精度软件模拟不得私自赋值。
- **算子族切分与流水经验**：调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`）核对目标算子族的典型切分、状态驻留与流水模型假设。
- **Roofline 引擎计算**：调用 [Roofline 与分片计算](skill:asc-harness-tools-compute-roofline) 消费公开硬件 JSON 与显式外存带宽假设执行离线估算。

## 四步估算流程

1. **确认计算模式、硬件事实快照与外存假设**：
   - 明确模式（`simd` / `simt` / `hybrid`）、输入输出 shape/dtype、目标 DAV_3510 SKU 与调用方显式给出的外存带宽假设（`--gm-bw-tbps` 或 `--hardware-json`）及固定启动开销（`--fixed-overhead-us`，默认 0）。
   - 通过 [硬件事实查询](skill:asc-harness-query-find-hardware-facts) 导出 `identity`、`specs`、`throughput` JSON 快照，禁止写死片上容量或核内吞吐。
2. **编写或复用计算流与用例（`<op>_flow.json` / `<op>_cases.json`）**：
   - 按 [Roofline 与分片计算](skill:asc-harness-tools-compute-roofline) 的流契约声明多模板路由、指令流（RegBase 或 SIMT API）与阶段依赖（`after` / `sync`），避免新增算子专属 Python 估算脚本。
3. **执行离线 Roofline 估算**：
   - 调用 [Roofline 与分片计算](skill:asc-harness-tools-compute-roofline) 传入硬件事实 JSON、计算流、用例与外存假设，生成逐 case 流水耗时（`mte2_us` / `vector_us` / `mte3_us`）、理论下界与瓶颈判定。
4. **审阅瓶颈归因与未建模成本**：
   - 逐 case 核对 `bound`、`model_status`（区分公开理论下界与条件估计）与未建模辅助开销；实测低于理论下界超过容差时标记异常并复核流定义与口径，真机 profiling 与仿真交由调用方另行安排。

## 交接契约

- 输入字段 计算流定义（张量规格与指令流及依赖）、目标型号（DAV_3510 SKU 标识）、外存假设（调用方显式给出的 GM 带宽或标定档案）
- 输出字段 理论估算（逐流水耗时与理论下界及瓶颈分类）、模型依据（硬件事实快照与显式效率假设）、未建模清单（辅助开销与未知指令缺口）
- 公共契约来源 `facts.v1`（硬件与吞吐真源）及 `asc-harness-tools-compute-roofline` 流契约
- 契约版本 随来源（硬件事实指纹与调用方外存假设版本）

## 独立验收

- 输入 合法的计算流与用例、目标 DAV_3510 硬件事实 JSON 快照以及显式外存带宽假设。
- 交付 逐 case 的理论时延、流水拆解、瓶颈判定与显式假设/未建模成本清单。
- 缺项 缺少外存带宽假设或某指令在 `facts.v1` 中无公开吞吐时显式报错或标注未建模，不得猜测默认值。
- 边界 仅产出设计期理论估算步骤与结论，不替代真机 profiling、仿真或源码修改。
