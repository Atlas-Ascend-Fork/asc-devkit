---
name: asc-harness-design-plan-simt-kernel
description: 在已选 SIMT 路线下设计或编写 Ascend C Device Kernel，处理 VF 组织、线程与 Warp 映射、非连续打包、索引位宽、访存、原子与多核同步。
---

# Ascend C SIMT Kernel 设计

本 Skill 只定义 SIMT 设备核函数的实施流程与约束核对步骤，不内嵌芯片容量常量、API 原型或 SIMT 长篇范式原文。Host 侧分核、线程分档与 `LAUNCH_BOUND` 契约由调用方输入，相关底层知识全部通过原子 Query Skill 动态获取。

## 底层能力调用约定

- **接口声明与限制**：调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`，含 `simt_scanner.py` 头文件扫描）核对 `__simt_vf__`、`Simt::VF_CALL`、原子、Warp 与同步接口签名。
- **硬件规格与指令吞吐**：调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`，如 `throughput --arch 3510 --model simt`）核实目标平台 SIMT 指令吞吐、UB 容量与对齐边界。
- **SIMT 编程范式与访存机理**：调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，如 `list --category design` 或 `topics --family simt`）查阅 128B Data Cache 读放大机理、线程步进与散写冲突、核内共享 UB、TensorList 解析与异构编译规范。

## 六步设计流程

1. **前置核对（算子族优先）**：确认算子族选型结果确实命中 SIMT 路线（如离散索引、条件分支或非连续打包），并接收调用方给出的 `blockDim`、线程分档、最大线程上限与 UB 预算，不私自覆写 Host 契约。
2. **组织三层 VF 结构**：按 `__simt_callee__` → `__simt_vf__`（配显式 `LAUNCH_BOUND`）→ `__aicore__ Process` 分层定义设备函数，核对 `Dim3` 启动参数与标量/指针传参约束，动态列表输入按 `ListTensorDesc` 核内解析。
3. **规划线程排布与索引位宽**：
   - 在全局 grid-stride 与核内分块 + 线程步进之间择一，明确线程与输出元素映射粒度（逐元素 / 每 warp 一输出 / warp 协作）。
   - 默认使用 32 位索引并在总元素或跨步可能溢出 INT32 时升至 64 位；高频多维坐标取余/整除改用 Magic 快除，空张量与尾块显式跳过越界访问。
4. **选定访存与非连续打包路径**：
   - 读侧按连续访问粒度与 128B Data Cache 扇区放大判据在 GM 直读、DCache 复用与 UB 规整中转间选型，禁止对细粒度随机读默认逐元素直读。
   - 非连续输入需要打包为连续布局时，按连续目标下标分配单写者线程，坐标展开 `offset + Σ(coord[d] × stride[d])` 并核对可达地址上下界。
5. **消解写侧冲突与核内/核间同步**：
   - 同址散写按 dtype 原子能力与确定性要求在原子直写、宽类型 workspace 三段式、排序归并单写与按目标分区间选型；高重复度时避免裸用原子直写。
   - 核内共享 UB 通过 `asc_get_phy_buf_addr` 标注地址空间并配块内屏障；多核 workspace 交换与多次 `VF_CALL` 之间补齐事件依赖链与内存可见性同步。
6. **核内计算映射与边界复核**：普通算术优先使用标准 C++ 运算符，仅在特定舍入、原子或特殊数学语义时调用显式 SIMT API；核验整除、非整除尾块、空张量与非对齐视图边界。

## 交接契约

- 输入字段 核约束（目标 SoC 与分核及线程数和 LAUNCH_BOUND）、算子语义（输入输出布局与 dtype 及访存模式）、接口证据（目标 SDK 版本）
- 输出字段 核设计（VF 组织与线程映射及索引位宽）、访存同步方案（GM/UB 选型与散写策略及事件链）、待核验边界（尾块与对齐及动态视图清单）
- 公共契约来源 目标 SDK 的 SIMT 编程接口规范及 `apis.v1` / `facts.v1` / `wikis.v1` 实查证据
- 契约版本 随来源（目标 SDK 版本）

## 独立验收

- 输入 Host 下发约束、目标 SoC、算子语义与 SDK 版本。
- 交付 含 VF 组织、线程映射、索引位宽、访存与同步方案及边界清单的 SIMT 核设计。
- 缺项 目标平台 SIMT 接口或吞吐未核实时标明缺口，不假设硬件支持。
- 边界 仅负责已选 SIMT 路线的 Device Kernel 设计，不替代 Host Tiling 搜索与上板实测。
