---
name: asc-harness-optimize-tune-loop-unrolling
description: 为 Ascend C 热点循环选择展开层级、因子和实现方式。适用于向量函数（VF）中 unroll_count 未生效、多阶段共用展开因子、手工展开后变慢、递推或归约受限、分片后短尾增多，以及需要从设备反汇编和同板对照确认展开收益的场景。
---

# 调优 Ascend C 循环展开

本 Skill 定义热点循环展开的受控实验与归因步骤；反汇编指令摘要委托给底层反汇编工具，工作量重建、P×W 参数拆解与显式分组模板通过底层知识库动态检索。优先复用已有证据，仅在调用方授权环境与预算后启动真机采集。

## 底层能力调用约定

- **展开变体与反汇编核对知识**：调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，检索 `loop-unroll-disassembly-variants`、`manual-unroll-can-regress`、`vf-hardware-loop-coding-rules` 等卡片）获取递推/归约/双缓冲展开约束、2×2 `P×W` 参数拆解矩阵、显式分组模板与 `VLOOP*`/`SLDI`/`SSTI` 判读规则。
- **设备反汇编与指令摘要**：调用 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 提取完整 `llvm-objdump -d` 文本并运行其 `inspect_unroll.py` 统计目标符号的字数、`words_sha256`、`op_counts` 与 `VLOOP*`。
- **同步与真机配对验收**：修改双缓冲或 950 SIMD C API 流水时调用 [C API 同步审计](skill:asc-harness-tools-audit-capi-sync) 核验同步配对；调用 [真机性能采集](skill:asc-harness-tools-profile-npu) 执行同卡交错配对计时。

## 五步展开调优流程

1. **量化单次迭代工作量与依赖形态**：记录目标循环原始步长 `B`、长度 `N`、跨迭代依赖（递推/独立输出/归约/双缓冲槽位）、掩码与尾块约束，将展开因子、累加链数与多阶段共用参数（如投影 `P` 与写回 `W`）拆分控制，保留未改基线。
2. **固定构建并核实实际生成代码**：固定芯片、工具链、编译选项与输入，调用 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 区分首段、中段、末段与融合克隆符号，使用 `inspect_unroll.py` 对照基线与候选的 `words_sha256`、`op_counts` 与 `VLOOP*`，换算真实动态迭代次数并检查资源报告与栈回存迹象。
3. **按证据推进编译提示或显式分组**：依次对照无提示、`unroll(disable)`、`unroll_count(2/4/1)`；若生成代码无变化或遇动态界限，按 `wikis.v1` 显式分组模板分离整组、整块与短尾，并检查 `P×W` 单改与组合交互。
4. **全量尾块精度与同步回归**：覆盖不足一组、整除、多 1 项、少 1 项与非零初态用例验证全部输出及终态；运算掩码不替代安全搬出长度，950 C API 流水变更须过 [C API 同步审计](skill:asc-harness-tools-audit-capi-sync)。
5. **同卡配对计时与决策交付**：用 [真机性能采集](skill:asc-harness-tools-profile-npu) 做同设备交错复测（每组恢复初态并保完整调用），交付决策表（形状域、阶段/循环层、原始步长、请求/实际因子、尾部处理、精度、配对时差、最差回退与保留版本）；无板时仅报告生成代码差异与待测清单。

## 交接契约

- 输入字段 循环（次数与依赖）、构建（编译选项与目标符号）
- 输出字段 展开因子（候选值）、指令差异（主循环与尾段）、整次耗时（同卡配对结果）
- 公共契约来源 目标编译器循环展开规范、调用方计时协议与 `wikis.v1` 展开核对卡片
- 契约版本 随来源（记录目标芯片、工具链版本及所用规范修订号）

## 独立验收

- 输入 循环源码、目标架构、编译参数和代表形状。
- 交付 比较基线与候选的指令摘要、尾段安全证据与完整调用结果。
- 缺项 缺少实测数据时仅报告生成代码差异，不凭静态指令条数断言提速。
- 边界 不依据源码 pragma 提示推断实际展开次数；性能结论以目标设备重复测量为准。
