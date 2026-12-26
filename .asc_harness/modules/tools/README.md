# Tool resource boundary

`skills.json` defines the first tool set exposed to the workflow. The routing
order is compile diagnostics, runtime correctness, performance collection,
report decoding, and performance analysis. The `asc-tools` Skill remains the
execution boundary and returns structured reports with environment and tool
versions. `msprof` is a declared fallback for capabilities absent from
`asc-tools`.

Set `ASC_TOOLS_ROOT` to an absolute `asc-tools` checkout path before invoking
tools that inspect upstream `asc-tools` assets.
Callers must load the specific Skill needed for the current evidence and
must not execute arbitrary files from the checkout.

## 结构化工具输出契约（`schemas/`）

`ToolUse` 原子技能统一通过 JSON Schema 向 `debug` / `optimize` / `test` 上层技能交付机读证据：

- [`schemas/npu-check.schema.json`](schemas/npu-check.schema.json)（`npu-check.v1`）：对应 `asc-harness-tools-check-npu`（`mssanitizer` memcheck / initcheck / racecheck / synccheck）。
- [`schemas/build-result.schema.json`](schemas/build-result.schema.json)（`build-result.v1`）：算子编译构建与首错输出契约。
- [`schemas/profile-metrics.schema.json`](schemas/profile-metrics.schema.json)（`profile-metrics.v1`）：对应 `asc-harness-tools-profile-npu` 与性能诊断交接契约。

## msOpProf 单算子调优

- 选择 `msprof op` 或独立 `msopprof` 采集目标 kernel，见[真机采集流程](../skills/tools/asc-harness-tools-profile-npu/SKILL.md)。
- 从逐 block 流水指标定位计算和搬运瓶颈，见[性能诊断流程](../skills/optimize/asc-harness-optimize-diagnose-performance/SKILL.md)。
- 从算子工程生成 HTML，或用已有 manifest 重绘，见[报告入口](../skills/tools/asc-harness-tools-generate-msopprof-report/SKILL.md)。

上游工具选择与指标解释分别见 asc-tools `7dfc222c` 的 `skills/tool-ops-tune/ops-collect/references/tool-routing.md` 和 `skills/tool-perf-analysis/references/input-contract.md`。
