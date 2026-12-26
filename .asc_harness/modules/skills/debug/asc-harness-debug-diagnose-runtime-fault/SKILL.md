---
name: asc-harness-debug-diagnose-runtime-fault
description: 定位 Ascend C 算子卡死、超时、崩溃和疑似内存访问故障。按故障证据分流调用 NPU 检测、反汇编、同步审计与精品排障知识卡完成根因定位与回归。
---

# Ascend C 算子运行期故障诊断

本 Skill 仅定义运行期故障（崩溃、卡死、超时、AIC/AIV Error）的证据采集与分流步骤；日志解析、主动内存/同步检测、反汇编与静态同步审计委托给底层 ToolUse Skill，错误码与典型故障模式通过底层 Query Skill 检索。

## 四步排障流程

1. **固定故障身份与结构化解析日志**：
   - 记录同一次失败的 device、进程、`kernelName`、`TilingKey`、时间戳与输入摘要；调用 [NPU 检测与日志解析](skill:asc-harness-tools-check-npu)（`parse_plog.py`）提取错误码（如 `507035`）、异常类型、core type、`EXCP DS` / `ERR_INFO` / 异常 PC。
2. **按症状分流调用底层原子工具**：
   - **越界 / 未初始化 / 核内同步竞争 / 偶发踩踏**：调用 [NPU 检测与日志解析](skill:asc-harness-tools-check-npu)（契约 `npu-check.v1`），按症状准备环境并执行单次 `memcheck` / `initcheck` / `racecheck` / `synccheck`。
   - **950 SIMD C API 挂起 / 死等 / 疑似漏配 notify-wait**：调用 [C API 同步审计](skill:asc-harness-tools-audit-capi-sync)（`--check deadlock` 或 `--check pair`）离线定位同步缺口与跨核配对问题。
   - **含 `EXCP DS` / `ERR_INFO` / 异常 PC 需落到具体指令**：调用 [设备代码反汇编](skill:asc-harness-tools-disassemble-device-code) 做异常 PC 精确反汇编。
   - **主机侧 Segfault / Abort**：启用 coredump 并使用 GDB 检查调用栈。
3. **检索已知故障模式与接口约束**：
   - 调用 [精品知识查询](skill:asc-harness-query-find-wikis)（契约 `wikis.v1`，如 `search "507035" --match literal`）核对已知运行期故障模式与二分回退步骤；未命中时走远程 MCP 兜底。
   - 核对搬运对齐、地址空间或跨核同步接口约束时，调用 [Kernel API 查询](skill:asc-harness-query-find-kernel-apis)（契约 `apis.v1`）与 [硬件事实查询](skill:asc-harness-query-find-hardware-facts)（契约 `facts.v1`）。
4. **最小复现回归**：修复后用原始最小触发用例复测，确认故障消失且未引入新精度/同步回归；单次未复现只记为观测结果。

## 交接契约

- 输入字段 设备（型号）、异常日志（plog 或崩溃文本）、构建（构建标识与产物）
- 输出字段 故障位置（日志或 PC 或源码位置）、结构化证据（关联检测与反汇编与同步审计结果）、复验建议（回归步骤）
- 公共契约来源 目标 CANN 运行日志规范、`npu-check.v1` 与 `wikis.v1` 排障依据
- 契约版本 随来源（日志对应的 CANN 版本）

## 独立验收

- 输入 异常日志、设备型号与构建标识。
- 交付 可追溯的故障位置、分流工具证据与可重放复验建议。
- 缺项 缺少反汇编或检测报告时保留日志级判断并列出待补项。
- 边界 禁止脱离证据根据异常地址猜测根因；不直接篡改只读原始日志。
