---
name: asc-harness-optimize-specialize-kernel-constants
description: 通过模板、constexpr 和 if constexpr 将 AscendC Kernel 的固定布局、Tile、尾块和算法配置常量化，由 Host 按运行时条件分发特化实例。适用于消减设备侧 Scalar 分支、地址计算和参数取数，并核对生成代码、VF 展开、寄存器和 UB 占用。
---

# AscendC Kernel 编译期常量化

本 Skill 定义单卡计算 kernel 的编译期特化与资源控制实验步骤，处理“算法与切分机制已定，但设备侧生成代码、分支、寄存器或热路径仍有开销”的问题；具体编码范式、编译器选项与硬件约束统一经底层原子 Skill 查证。

## 底层能力调用约定

- **编译期范式与编译器控制知识**：调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，检索 `template-specialization-fastdiv-addressing`、`compiler-vf-inline-spill-controls` 等卡片）获取配置结构体矩阵、单 TU 实例化、`ArgSlot` 参数槽位复制、load-time transform、FastDivMod/64 位进位地址、VF 拆分/内联、UB 布局断言与按 buffer L2 hint 做法。
- **接口与硬件约束核对**：调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）核实目标 SDK 的向量指令与 cache mode 声明；调用 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`）核实可用 UB 容量与对齐粒度。
- **生成代码与性能验证**：调用 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 核对实际执行的特化符号与指令形态，调用 [真机性能采集](skill:asc-harness-tools-profile-npu) 做同设备配对计时。

## 五步实验流程

1. **锁定基线与瓶颈证据**：保存基线源码、Host 路由、TilingData、编译命令、工具链版本与加载二进制指纹；确认 profile 指出循环控制、函数调用、spill、UB 容量、L2 流量或入口参数取数是真实开销，不凭猜测引入特化或编译器开关。
2. **收敛可枚举编译期配置与单 TU 矩阵**：将 `kTile`、尾块开关、融合开关、L2 store mode 等放入配置类型并用 `if constexpr` / `static_assert` 前置约束；Host 仅按已验证的运行时谓词直接分派，不把任意运行时值当模板参数；按“单配置单编译单元”组织矩阵并保留通用回退路径。
3. **逐项对照单机制改动**：一次只改变一个机制（如模板特化、VF 拆分/内联、FastDivMod、L2 hint 或单个编译器选项）。每条非默认编译选项绑定“最小源码 + 目标架构 + 编译器版本 + 完整命令 + 资源报告”；启用 `--cce-disable-vf-stack-reserved-ubuf` 前须先用压力实例验证工具链对 spill 报错而非静默扣除 UB。
4. **核对分派命中与生成代码**：构造边界两侧、谓词交集与全不命中合法输入，核对预期路由、Host 实际命中、加载产物与 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 的实际符号；无尾实例必须逐块核对有效长度、起始地址与行距对齐。
5. **精度与同板配对验收**：候选须先通过正式 Golden 与全量边界用例，再用 [真机性能采集](skill:asc-harness-tools-profile-npu) 在同设备同入口配对复测；仅当设备时间线与完整调用时延均改善且最差 shape / 资源预算无回退时保留。

## 交接契约

- 输入字段 源码（内核与分发入口）、常量约束（取值范围）
- 输出字段 特化条件（分发谓词与实例映射）、改动（代码差异）、回退路径（通用实现）
- 公共契约来源 调用方的算子接口、目标 SDK 编译规范与 `wikis.v1` 编译期范式
- 契约版本 随来源（算子接口修订号与目标 SDK 版本）

## 独立验收

- 输入 源码和已知常量约束。
- 交付 特化条件、改动、生成代码/资源证据及回退路径。
- 缺项 常量不确定时保留通用路径；无实测数据时仅交付生成代码与资源对比。
- 边界 不扩大特化适用范围，不凭“可能更快”开启未验证的编译器选项或 `volatile`。
