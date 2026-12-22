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

## msOpProf 单算子调优

- 选择 `msprof op` 或独立 `msopprof` 采集目标 kernel，见[真机采集流程](../skills/tools/asc-harness-tools-profile-npu/SKILL.md)。
- 从逐 block 流水指标定位计算和搬运瓶颈，见[性能诊断流程](../skills/optimize/asc-harness-optimize-diagnose-performance/SKILL.md)。
- 从算子工程生成 HTML，或用已有 manifest 重绘，见[报告入口](../skills/tools/asc-harness-tools-generate-msopprof-report/SKILL.md)。

上游工具选择与指标解释分别见 asc-tools `7dfc222c` 的 `skills/tool-ops-tune/ops-collect/references/tool-routing.md` 和 `skills/tool-perf-analysis/references/input-contract.md`。
