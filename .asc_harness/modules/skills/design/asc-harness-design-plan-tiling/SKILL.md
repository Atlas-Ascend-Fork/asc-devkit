---
name: asc-harness-design-plan-tiling
description: 设计 Ascend C 算子的 Host Tiling 与下发契约。按 SIMD、SIMT 或 Cube 路径规划分核、片上存储、blockDim、线程数、tilingKey 和 workspace。
---

# Ascend C Host Tiling 设计

本 Skill 只定义 Host 侧分核、分块、Buffer 预算与下发契约的方法论步骤，不内嵌芯片容量数字或算子族经验原文。所有硬件数值、算子族路由规律与接口约束均通过底层原子 Query Skill 动态获取。

## 四步设计流程

### Step 1：固定硬件与接口硬约束
- 调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`，由 `cannbot-knowledge/hardware_bundle` 提供）核实目标 SoC 的可用核数、UB/L1/L0 容量、对齐粒度、数据通路与核内指令吞吐，**禁止手写芯片容量常量**。
- 若存在接口布局、对齐或取值范围疑问，调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）取证；需要主模板对照时调用 [样例查询](skill:asc-harness-query-find-samples)（契约 `samples.v1`）。

### Step 2：按算子族检索 Tiling 路由范式
- 调用 [精品知识与专题查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，如 `topics --family <算子族>` 或 `search "<算子族> tiling" --platform <平台> --category design`）获取该算子族的合轴条件、路径路由（SIMD / SIMT / Cube）与对齐规则；未命中时由该 Skill 路由至远程 MCP 兜底。

### Step 3：规划分核、片上切分与 Buffer 复用
1. **多核切分**：确定切分维度、`blockDim` 与逻辑任务到核的映射，核对负载均衡、尾块/尾带长度、波次下界与空输入边界。
2. **片上切分与双缓冲**：以 Step 1 实查的可用容量为上限推导 `tileSize` 与 chunk 数，优先复用生命周期不重叠的临时 Buffer，核对 32B/256B 对齐与 workspace 需求。
3. **分派与分支覆盖**：定义 `tilingKey` 分派条件，覆盖大/小 shape、非对齐尾块、dtype 变体与极值边界。

### Step 4：输出可核验的下发契约
- 交付分核公式、每块负载与尾块覆盖证明、Buffer 预算表（附硬件事实出处）、`tilingKey` 分支表与 workspace 大小计算公式。

## 交接契约

- 输入字段 输入形状（维度与边界）、数据类型（元素类型与布局）、目标平台（SoC 型号与架构）
- 输出字段 分核（逻辑任务与启动块映射）、分块（块大小与对齐证明）、尾块（覆盖范围与 workspace 契约）
- 公共契约来源 目标 SDK 的 Host Tiling 接口规范与 `facts.v1` / `wikis.v1` 实查证据
- 契约版本 随来源（目标 SDK 版本）

## 独立验收

- 输入 形状、数据类型、目标 SoC 与算子语义。
- 交付 带硬件事实出处的分核、分块、Buffer 复用与尾块覆盖证明。
- 缺项 平台参数或接口限制未核实时保留待核实项，不凭经验假设。
- 边界 仅产出 Host Tiling 与下发契约，不代替设备核函数实现。
