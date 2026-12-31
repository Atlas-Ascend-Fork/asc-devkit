# `.asc_harness/modules/` 能力模块总览

本目录存放 `asc-devkit` 仓库直供的底层原子能力模块与方法论 Skill；硬件事实（`facts`）与 C API / 算子开发精品知识库（`wikis`）由外部真源仓 `cannbot-knowledge` 提供，经 [provider_bridge.py](../scripts/provider_bridge.py) 统一校验与挂载，不在本目录保留静态副本（详见 [PROVIDER.md](../PROVIDER.md) 与 [provider.json](../provider.json)）。

| 模块 | 来源 | 契约版本 | 职责与入口 |
| --- | --- | --- | --- |
| [`apis/`](apis/README.md) | 本仓直供 | `apis.v1` | `asc-devkit` 只读访问白名单、C API 本地注释规则、4 级 FTS5 头文件索引与 SIMT 原生头文件扫描 |
| [`samples/`](samples/README.md) | 本仓直供 | `samples.v1` | 去 CANNBENCH 的独立可编译 C API 算子样例库与可检索阅读面 |
| [`tools/`](tools/README.md) | 本仓直供 | `tools.v1` | 调试、仿真与性能分析工具（`asc-tools` / `msprof`）访问边界与输出 JSON Schema |
| [`skills/`](skills/README.md) | 本仓直供 | `skill-spec.v1` | 本仓 23 个独立 Skill（2 SDK Query + 8 ToolUse + 13 上层薄方法论） |
| `facts`（外部挂接） | `cannbot-knowledge` | `facts.v1` | 多代 NPU 硬件规格与核内指令吞吐库（47 表 + 24 视图）及 `asc-harness-query-find-hardware-facts`，见 [external/cannbot-knowledge.md](../external/cannbot-knowledge.md) |
| `wikis`（外部挂接） | `cannbot-knowledge` | `wikis.v1` | C API / Ascend C 精品知识卡、16 类算子优化/Tiling/排障专题分册及 `asc-harness-query-find-wikis`，见 [external/cannbot-knowledge.md](../external/cannbot-knowledge.md) |

## 快速体检与挂接外部模块

```sh
# 1. 查看全部 6 大模块（本仓 4 模块 + 外部 2 Bundle）与 25 个 Skill 就绪状态（零网络）
python3 .asc_harness/scripts/provider_bridge.py --status

# 2. 一键将本地模块 + cannbot-knowledge（facts/wikis）装配到工作区
python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode standalone
```
