# 底层原子 Query Skills（共 4 个：2 本仓 + 2 外部真源）

Ascend C 算子开发体系规定了 **4 个底层必装原子 Query Skill**，按数据源唯一真源分布在两个仓库中（详见 [PROVIDER.md](../../../PROVIDER.md) 与 [external/cannbot-knowledge.md](../../../external/cannbot-knowledge.md)）：

| Skill ID | 来源仓 | 契约版本 | 适用查询场景 | 入口 |
| --- | --- | --- | --- | --- |
| `asc-harness-query-find-kernel-apis` | 本仓（`asc-devkit`） | `apis.v1` | C API 声明、重载、L0/L2 注释契约、常驻规则与 SIMT 原生头文件原型 | [SKILL.md](asc-harness-query-find-kernel-apis/SKILL.md) |
| `asc-harness-query-find-samples` | 本仓（`asc-devkit`） | `samples.v1` | 独立可编译的 Ascend C 算子样例与参考实现 | [SKILL.md](asc-harness-query-find-samples/SKILL.md) |
| `asc-harness-query-find-wikis` | `cannbot-knowledge`（外部挂接） | `wikis.v1` | C API / Ascend C 跨接口经验、精度与性能排障模式卡、优化与 Tiling 专题分册 | [external/cannbot-knowledge.md](../../../external/cannbot-knowledge.md) |
| `asc-harness-query-find-hardware-facts` | `cannbot-knowledge`（外部挂接） | `facts.v1` | 多代 NPU 硬件规格、内存层级、数据通路、dtype 支持与核内指令吞吐事实 | [external/cannbot-knowledge.md](../../../external/cannbot-knowledge.md) |

> **为什么本目录不放 `find-wikis` 和 `find-hardware-facts` 的同名占位目录？**
> 共享门禁 `contracts/skill-spec.json` 强制保证两仓全局 Skill 零重名、零副本回流；工作区初始化或执行 `provider_bridge.py --bootstrap` 后，全部 4 个 Query Skill 会统一平铺挂载到 `$ASC_WORKSPACE/.agents/skills/`（及 `.agent/skills/`）。

## 检查就绪状态与一键补齐外部 Query Skill

```sh
# 零网络检查全部 Query Skill 状态
python3 .asc_harness/scripts/provider_bridge.py --status --workspace "$ASC_WORKSPACE"

# 一键整套挂载本仓 + cannbot-knowledge（全部 24 个 Skill，不含 repos/；仅增量挂外部 2 个 Query Skill 可改用 --mode attach）
python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode standalone
```

未本地挂载时，Agent 可按 [AGENT_GUIDE.md](../../../AGENT_GUIDE.md) 约定通过 `cannbot-knowledge` 远程只读 MCP 兜底检索。
