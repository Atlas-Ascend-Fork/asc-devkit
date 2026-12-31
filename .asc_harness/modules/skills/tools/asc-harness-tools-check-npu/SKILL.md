---
name: asc-harness-tools-check-npu
description: 原子工具技能：解析 CANN 运行期 plog 异常摘要，并在目标 NPU 环境准备与执行 mssanitizer（memcheck/racecheck/initcheck/synccheck）检测越界、未初始化内存与核内同步竞争，按 npu-check.v1 输出结构化证据。
---

# NPU 运行日志解析与内存同步检测（`tools-check-npu`）

本 Skill 是 `ToolUse` 层原子工具技能，提供运行期故障的确定性日志解析与 `mssanitizer` 主动检测执行能力，不做根因推断或源码改写。

## 内置脚本与执行步骤

1. **离线解析 plog 故障摘要（`scripts/parse_plog.py`）**：
   - 从工作区根目录直接调用（支持 `--plog <path>` 或位置参数），提取结构化错误码（如 `507035`）、异常类型、core type、`EXCP DS`、`ERR_INFO` 与异常 PC：
   ```bash
   python3 .agents/skills/asc-harness-tools-check-npu/scripts/parse_plog.py --plog /path/to/device-os.log
   ```
2. **准备 sanitizer 检测构建（`scripts/run_memcheck_pre.sh` + `scripts/memcheck_input.json.template`）**：
   - 核对目标 SoC、CANN 工具链与 `mssanitizer` 可执行路径；必要时按 `scripts/memcheck_input.json.template` 准备检测配置并调用 `scripts/run_memcheck_pre.sh` 准备 sanitizer 环境。若目标架构或模式不受支持，直接返回 `status: "unsupported"` 与原因。
3. **按检错目标执行单次 `mssanitizer` 模式**：
   - 越界/非法地址访问：`mssanitizer --tool=memcheck -- <运行命令>`
   - 未初始化读：`mssanitizer --tool=initcheck -- <运行命令>`
   - 核内/跨流水竞争：`mssanitizer --tool=racecheck -- <运行命令>`
   - 同步配对异常：`mssanitizer --tool=synccheck -- <运行命令>`
4. **落盘原始日志并输出结构化结果**：保存原始日志到证据目录，按 `.asc_harness/modules/tools/schemas/npu-check.schema.json`（`npu-check.v1`）提取 `status`、`exit_code`、`findings`（`kind` / `severity` / `address_space` / `pc_offset` / `summary`）与 `evidence_dir`。

## 交接契约

- 输入字段 运行日志或命令（plog 路径或待检核函数触发命令）、检测模式（parse_plog 或 memcheck 或 initcheck 或 racecheck 或 synccheck）、目标平台（SoC 型号与环境标识）、证据目录（原始日志保存路径）
- 输出字段 检测结果（符合 npu-check.v1 的 JSON 载荷或 plog 异常摘要）、原始日志路径（mssanitizer 或 plog 位置）、异常摘要（错误码及越界地址空间与 PC 偏移）
- 公共契约来源 .asc_harness/modules/tools/schemas/npu-check.schema.json
- 契约版本 v1

## 独立验收

- 输入 可读的 plog 文件，或可运行的最小复现命令、目标检测模式与可用 NPU 执行环境。
- 交付 符合 `npu-check.v1` 的结构化检测结果、plog 关键字段与原始日志路径。
- 缺项 工具缺失、权限不足或设备不支持指定模式时返回 `unsupported` / `error` 并附修复建议，不得伪造 `pass`。
- 边界 仅采集并结构化工具与日志输出，不修改算子源码，不调用其他 Skill。
