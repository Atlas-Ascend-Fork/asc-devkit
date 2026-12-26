---
name: asc-harness-debug-diagnose-precision
description: 定位并修复已经观察到的 Ascend C 算子数值差异。固定 Golden、容差和失败输入，分析误差形态、最小复现、二分定界并执行正式回归。
---

# Ascend 算子精度调试

本 Skill 只维护精度调试的证据纪律与 7 步定界流程；张量误差统计与边界输入构造委托给底层 ToolUse Skill，故障模式卡、硬件行为与接口舍入约束统一通过底层 Query Skill 动态检索，不在此内嵌脚本或静态故障表。

## 核心调试纪律

1. **口径先行**：未确认 Golden 来源、外部给定容差（无默认值）与正式回归工具前，禁止改代码；缺失容差时只报告客观误差事实。
2. **形态工具化**：误差分布结论必须来自 [精度校验与误差分析](skill:asc-harness-tools-verify-precision) 或正式校验器输出，禁止肉眼判读数组。
3. **先检索再读源码**：定位到误差形态与发散 stage 后，先查知识卡与 API 约束，再带着具体假设定点读源码。
4. **先实测最小方案**：参数/枚举级修复必须先实测记录，禁止跳过最小验证直接引入复杂重构；修复完成只以正式回归工具判定为准。

## 七步定位流程

1. **Step 0 口径确认**：固定 Golden、容差来源、随机种子、输入分布与正式回归工具；记录设计文档路径（如有）。
2. **Step 1 误差形态**：导出 NPU 输出与 Golden，调用 [精度校验与误差分析](skill:asc-harness-tools-verify-precision)（`error_analysis.py`）计算逐位置误差分布（`max_abs` / `max_rel` / `first_bad_index` / 特殊值 / `verdict`）。
3. **Step 2 最小复现与稳定性分流**：缩减到最小失败 shape 并连跑 3–5 次比对一致性；结果一致走逻辑/数值路径，偶发不一致转同步/内存竞争排查。
4. **Step 3 二分定界**：从输出向输入逐 stage dump 中间结果，锁定首个发散 stage 与触发条件；需要边界探针时调用 [精度校验与误差分析](skill:asc-harness-tools-verify-precision)（`gen_boundary_test.py`）构造零值、极值、subnormal、NaN/Inf 与非对齐尾块输入。
5. **Step 4 知识、硬件与 API 检索**：
   - 调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，按 `{误差形态, 发散 stage, dtype}` 检索精度模式卡，如 subnormal/FTZ、累加顺序、尾块非对齐等；未命中走 MCP 兜底）。
   - 怀疑指令舍入、模式枚举或类型转换时，调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）核对声明与舍入契约；核对目标芯片变体、数据通路与 dtype 硬件能力时调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`）。
6. **Step 5 假设驱动源码核对**：携带 Step 1–4 证据定点检查假设相关函数，对照设计契约确认根因。
7. **Step 6–7 修复回归与交付**：以正式工具回归原失败用例、最小复现与边界集，输出包含根因类别、容差来源、API 语义依据与回归结果的根因报告。

## 交接契约

- 输入字段 实测输出（张量）、参考输出（张量）、容差（外部给定判据）
- 输出字段 异常位置（元素索引）、误差分布（机读统计值）、复现条件（最小用例与根因依据）
- 公共契约来源 任务指定的精度校验规范与 `wikis.v1` / `apis.v1` / `facts.v1` 查询证据
- 契约版本 随来源（正式校验器版本或修订号）

## 独立验收

- 输入 实际输出、参考输出、容差标准与失败用例。
- 交付 附机读统计的异常位置、误差分布、复现条件与正式回归记录。
- 缺项 缺参考输出或容差时标明无法判定，仅输出客观差异。
- 边界 诊断定位完成不代表算子精度已通过正式验收。
