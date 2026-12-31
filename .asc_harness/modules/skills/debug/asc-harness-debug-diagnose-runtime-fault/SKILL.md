---
name: asc-harness-debug-diagnose-runtime-fault
description: 定位 Ascend C 算子运行期卡死、超时、崩溃、设备或主机错误码以及疑似内存访问故障。按故障证据分流调用日志解析、NPU 检测、反汇编、同步审计与精品排障知识卡完成根因定位与回归。
---

# Ascend C 算子运行期故障诊断

本 Skill 仅处理算子运行期故障（设备异常、卡死超时、进程崩溃、主机/ACL 返回码异常与疑似内存踩踏）；日志解析、主动内存/同步检测、反汇编与静态同步审计委托底层 ToolUse Skill，具体故障模式与接口/硬件约束通过底层 Query Skill 按需检索，不在入口硬编码特定平台或单卡处置正文。若报错发生在 `bisheng`/LLVM 编译构建阶段（含编译器自身 `Segmentation fault`），退出本流程并转编译期故障诊断。

## 四步排障流程

1. **固定运行现场与首错取证**
   - 记录同一次失败的设备型号、进程/线程、`kernelName`、`TilingKey`、时间戳、输入摘要、构建标识、源码版本与最早非零返回码/原始错误日志；Host/ACL 返回码异常在同线程后续调用前先保存 `aclGetRecentErrMsg()`。
   - 存在 plog 时，先调用 [NPU 检测与日志解析](skill:asc-harness-tools-check-npu)（`parse_plog.py`）提取错误码（如 `507035`/`507015`）、异常类型、core type、`EXCP DS`、`ERR_INFO` 与异常 PC；工具未识别时以原始 plog 首错为准，不得当作无故障。

2. **按现场证据分流调用底层原子工具**
   - **含 `EXCP DS` / `ERR_INFO` / 异常 PC 需落到具体指令**：调用 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 做异常 PC 精确反汇编。
   - **疑似越界、未初始化、核内竞争、偶发踩踏或无异常码静默写坏**：调用 [NPU 检测与日志解析](skill:asc-harness-tools-check-npu)（契约 `npu-check.v1`），按症状准备环境并执行单次 `memcheck`、`initcheck`、`racecheck` 或 `synccheck`。
   - **卡死、流同步超时（含 `aclrtSynchronizeStream` 超时）或疑似同步漏配**：收集阻塞位置、stream/device、超时时间与同步日志；涉及 950 SIMD C API 或显式 `notify/wait` 配对时调用 [C API 同步审计](skill:asc-harness-tools-audit-capi-sync)（`--check deadlock` 或 `--check pair`），需动态验证核内同步时叠加 `synccheck`（不因同时出现 `507035`/`507015` 而跳过同步排查）。
   - **主机侧运行二进制触发 `Segmentation fault` / `Abort`**：启用 coredump 并使用 GDB 检查调用栈；若栈帧损坏或指向驱动内部，转 `memcheck` 排查上游内存踩踏。
   - **Host、ACL 或 Tiling 返回码异常**：保留 `aclGetRecentErrMsg()`、首错返回码与完整调用链，不将非崩溃类返回码错误强行归入设备异常分支。

3. **动态检索知识卡、接口与硬件约束**
   - 调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`），按 `{目标平台, 单个具体错误码或首错现象}` 检索（精确错误码优先 `--match literal` 单码检索，避免多码混拼稀释命中；按需结合 `--platform`、`--category debugging` 或 `--tag symptom/device-error|hang|crash|oob`）；本地未命中时按 `wikis.v1` 提示走远程 MCP 兜底。
   - 核对搬运对齐、地址空间、跨核同步或接口约束时，调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）与 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`），禁止凭经验猜测。

4. **最小复现与回归验收**
   - 固定能稳定复现故障的最小用例，修复后沿原构建与运行触发条件复测，确认原故障消失且未引入新精度或同步回归。
   - 输出故障位置、结构化检测/反汇编/同步审计证据、未补齐项及可重放回归命令；单次未复现仅记为观测结果。

## 交接契约

- 输入字段 设备（目标芯片型号）、异常日志（plog 或返回码或崩溃文本）、构建（构建标识与产物）
- 输出字段 故障位置（日志或 PC 或源码位置）、结构化证据（日志解析与检测与反汇编与同步审计与知识卡结果）、复验建议（可重放回归步骤）
- 公共契约来源 目标 CANN 运行日志规范、`npu-check.v1`、`wikis.v1`、`apis.v1` 与 `facts.v1`
- 契约版本 随来源（运行日志与检测产物对应的 CANN 版本）

## 独立验收

- 输入 运行期异常日志、设备型号与构建标识。
- 交付 可追溯的故障位置、分流工具与知识卡证据及可重放复验建议。
- 缺项 缺少反汇编、检测报告或最小复现时保留日志级判断并列出待补项。
- 边界 禁止脱离证据根据异常地址猜测根因，不直接篡改只读原始日志，不承接编译期故障，不在 Skill 入口复制知识卡中的具体处置步骤。
