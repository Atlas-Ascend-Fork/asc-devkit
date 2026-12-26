---
name: asc-harness-tools-simulate-npu
description: 支持只读查询已有仿真指标。使用 npusim 对 Ascend950 算子执行精度或性能仿真，生成或读取 summary、指令 trace 与源码映射。适用于无真机的验证和提取仿真证据。
---

# NPU 仿真器使用指南

## 只读指标查询

收到已有仿真结果的字段解释请求时，按版本和字段路径查[仿真指标说明](references/performance-metrics-reference.md)。核对给定摘要与核覆盖范围，返回字段含义、单位、分母、缺失含义和依据。缺少摘要段或未覆盖目标核时说明影响。到此返回，不启动 npusim、不生成 trace、不修改归档。

## 仿真任务

显式请求仿真时交付 `summary.json`、trace、逐核忙闲周期、重叠比例和源码映射。瓶颈归因与代码修改由调用方另行安排。

## 概述

CANN Simulator 是一款面向算子开发场景的 SoC 级芯片仿真工具，通过 `npusim` 命令行工具提供以下能力：

> **Note**: Starting from CANN 9.2.0, the command-line tool has been renamed from `cannsim` to `npusim`. The old `cannsim` command still works but is deprecated. Output directories and log files are also renamed (`npusim_*` / `npusim.log` instead of `cannsim_*` / `cannsim.log`). This skill uses `npusim` in all examples.

- **精度仿真**：输出 bit 级精度结果，协助算子精度验证
- **性能仿真**：输出指令流水图，协助定位性能瓶颈


### npusim 主命令

`npusim` 是性能仿真分析的命令行入口，提供两个子命令：

| 子命令 | 功能 | 说明 |
|--------|------|------|
| `npusim record` | 执行仿真 | 在仿真环境中运行用户程序，记录仿真数据 |
| `npusim report` | 生成报告 | 基于仿真结果生成性能分析报告和流水线图 |

**使用方式**：`npusim <子命令> [选项]`

## 适用场景

| 场景 | 说明 |
|------|------|
| 无 NPU 硬件环境 | 在没有真实 NPU 硬件的情况下进行算子开发 |
| 精度验证 | 需要 bit 级精度验证的场景 |
| 性能调优 | 需要分析指令流水、定位性能瓶颈 |
| 资源受限 | 芯片资源紧缺时的替代验证方案 |

### 使用约束

| 约束项 | 说明 |
|--------|------|
| 芯片限制 | 仅支持 Ascend 950 芯片架构 |
| 单卡场景 | 仅支持单卡，代码中只能设置为 0 卡 |
| 算子类型 | 仅支持 AI Core 计算类算子（不支持 MC2/HCCL） |
| 架构限制 | 支持 X86，ARM |

## 使用步骤

### 1. 执行仿真

```bash
# 精度仿真 + 性能仿真（生成报告）
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report

# 指定输出目录
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report -o ./sim_output

# 传递算子自定义参数
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report -u "--shape 1024,1024 --dtype float16"
```

### 2. 生成性能报告

```bash
# 从仿真结果生成流水线报告（默认当前目录）
npusim report -e ./npusim_Ascend950_*

# 指定输出目录
npusim report -e ./npusim_Ascend950_* -o ./report_output

# 指定查看的 Core ID
npusim report -e ./npusim_Ascend950_* -n 0         # 查看单个 core
npusim report -e ./npusim_Ascend950_* -n 0-2       # 查看 core 范围
npusim report -e ./npusim_Ascend950_* -n 0-2,5,12-14  # 混合格式
npusim report -e ./npusim_Ascend950_* -n all       # 查看所有 core
```

### 3. 查看输出文件

```
npusim_output/
├── npusim.log                         # 仿真执行日志
├── record/                            # 仿真原始数据
└── report/
    └── results/
        └── kernel_*_reports/
            ├── summary.json           # ★ 结构化性能汇总（核心指标源）
            ├── trace_core0.json       # 指令流水图（Chrome Tracing）
            └── ...
```

### 4. 性能瓶颈定位（Trace 空泡分析）

npusim 生成的 `trace_core*.json` 是 Chrome Trace Format，包含每个 core 各 pipeline（SCALAR/VECTOR/MTE2/CUBE 等）的指令级周期事件。按 `references/pipeline-bubble-analysis.md` 的判定标准自主分析：

> 提示：trace 分析成本高。建议先用 `summary.json` 做快速诊断（见证据交接），仅在需要确认根因时下钻到 trace。

**分析目标**：定位主 pipeline（VECTOR/CUBE）idle 空泡的根因。

**核心方法**：
1. **空泡分类**：按 7 大类 / ~30 子类型标准判定等待原因（DATA_STALL、SCALAR_OVERHEAD、STRUCTURAL 等）
2. **因果归因**：检查"主 pipeline idle 时谁在 busy"，追踪具体阻塞源
3. **周期性模式检测**：判断空泡是系统性（每个 tile 重复）还是偶发
4. **重叠度判定**：验证双缓冲是否生效（MTE2 与 VECTOR/CUBE 时间重叠比例）
5. **源码定位**：对 trace 中的 PC 执行地址→源码行映射，将阻塞指令关联到 AscendC 源码。先确认前置条件：仿真时使用 `-g` 保留 debug/line info、未 strip，且映射 ELF 与仿真运行产物一致

> PC 映射要求：保留 `-g` / line info、不 strip、使用与仿真运行一致的 ELF；`.aicore_binary` 需先用 `msobjdump --extract-elf` 抽取内嵌设备 ELF。详见 [references/pc-source-mapping.md](references/pc-source-mapping.md)。

## 命令参考

### npusim record - 执行仿真

在 AscendOps 仿真环境中运行用户程序，记录仿真数据。

**基本语法**：`npusim record <user_app> -s <SOC_VERSION> [选项]`

| 参数 | 简写 | 必填 | 说明 |
|------|------|------|------|
| `user_app` | - | 是 | 用户编译后的可执行程序路径 |
| `--soc-version` | `-s` | 是 | 目标芯片版本（如 Ascend950） |
| `--gen-report` | `-g` | 否 | 仿真结束后生成性能报告 |
| `--output` | `-o` | 否 | 仿真结果输出目录 |
| `--user-option` | `-u` | 否 | 传递给用户程序的自定义参数 |

**示例**：
```bash
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report -o ./sim_output
npusim record ./ascendc_kernels_bbit -s Ascend950 --gen-report -u "--shape 1024,1024"
```

### npusim report - 生成性能报告

基于仿真结果生成可视化的性能分析报告和指令流水线图。

**基本语法**：`npusim report -e <EXPORT_FOLDER> [选项]`

| 参数 | 简写 | 必填 | 说明 |
|------|------|------|------|
| `--export` | `-e` | 是 | 仿真结果文件夹路径（npusim record 的输出） |
| `--output` | `-o` | 否 | 流水线图输出目录 |
| `--core-id` | `-n` | 否 | 指定 Core ID（支持 0、0-2、0-2,5、all 等格式） |

**示例**：
```bash
npusim report -e ./npusim_Ascend950_*
npusim report -e ./npusim_Ascend950_* -n 0-2
npusim report -e ./npusim_Ascend950_* -n all -o ./report_output
```

> 详细命令参数、输出目录结构、返回值说明见 [references/simulator-advanced.md](references/simulator-advanced.md)

## 常见问题

| 问题 | 解决方法 |
|------|---------|
| 仿真失败 | 确保代码中只设置 0 卡，仅使用 AI Core 计算算子 |
| 性能报告未生成 | 确保使用 `--gen-report` 参数 |
| 找不到仿真结果 | 使用 `-o` 指定输出目录，或检查当前目录下的 `npusim_*` 文件夹 |

## 参考资料

| 文件 | 内容 | 何时查阅 |
|------|------|---------|
| `references/simulator-advanced.md` | 仿真进阶命令参考 | 需要高级参数或批量仿真时 |
| `references/troubleshooting.md` | 问题排查指南 | 仿真失败或报告未生成时 |
| `references/pipeline-bubble-analysis.md` | 指令流水空泡分类、因果归因、周期性模式检测 | 生成 trace 后，定位性能瓶颈根因时 |
| `scripts/trace_bubble_analyzer.py` | 自动化空泡分析脚本（兼容 msprof/npusim 双格式） | 批量分析多核 trace 或获取预分析报告时 |
| `scripts/pipeline_bound_analyze.py` | 逐流水单元 busy/气泡耗时统计与 bound 类型判定（MTE2/CUBE Bound 等） | 需要量化各 pipe 占比、自动判定瓶颈类型时 |
| `references/pc-source-mapping.md` | PC 地址→AscendC 源码行映射的前置条件、命令和输出解读 | trace 中已有 PC，需要定位阻塞指令源码时 |
| `references/performance-metrics-reference.md` | summary.json 字段、阈值、Analysis Priority | 分析 summary.json 时 |
| `scripts/map_pc_to_source.py` | PC→源码行映射脚本，封装 `llvm-symbolizer` | trace 中已有 PC，需要定位阻塞指令源码时 |

---

## 证据交接

交付 `summary.json`、所需 `trace_core*.json`、仿真命令、目标平台和产物身份。已有 summary 可直接提取核数、逐核负载与流水利用率，并保留指标缺失说明。记录仿真器版本、核范围和字段定义来源。缺少版本或定义时保留原值，列出未确认字段，将瓶颈归因交回调用方。

## 交接契约

- 输入字段 程序（仿真目标）、输入（用例数据）、平台（目标芯片）
- 输出字段 仿真摘要（观测值）、周期（仿真周期数）、覆盖范围（已观测事件）
- 指标说明来源 本包 npusim 指标和轨迹格式说明
- 工具版本 随来源（生成轨迹的仿真器版本）

## 独立验收

- 输入 程序、输入和目标平台。
- 交付 仿真摘要、周期与覆盖范围。
- 缺项 缺少轨迹时仅报告可观察项。
- 边界 不将仿真结果标为真机耗时。
