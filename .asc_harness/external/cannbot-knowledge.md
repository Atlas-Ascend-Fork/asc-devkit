# 外部知识与硬件事实能力声明（`cannbot-knowledge`）

为保证两仓正交与唯一真源（见 [PROVIDER.md](../PROVIDER.md) 与 [provider.json](../provider.json)），**硬件事实库**与 **Ascend C / C API 精品知识库**不以副本形式存放在 `asc-devkit` 中，而是由 `cannbot-knowledge` 仓库以对称自包含 Bundle 方式唯一维护，并由 [provider_bridge.py](../scripts/provider_bridge.py) 统一校验、建缓存并装配进算子工作区。

## 1. 提供的能力与挂载位置

| 能力模块 | 外部 Bundle 路径（`cannbot-knowledge` 内） | 契约版本 | 对应原子 Query Skill | 工作区挂载位置 | 本地缓存命名空间 |
| --- | --- | --- | --- | --- | --- |
| **硬件事实与核内指令吞吐**（`facts`） | `knowledge/common/hardware_bundle/` | `facts.v1` | `asc-harness-query-find-hardware-facts` | `$ASC_WORKSPACE/.asc_harness/resources/facts` + `.agents/skills/asc-harness-query-find-hardware-facts` | `$ASC_HARNESS_CACHE_DIR/hardware/` |
| **C API / 算子开发精品知识卡与专题分册**（`wikis`） | `knowledge/ops/ascendc/wiki_bundle/` | `wikis.v1` | `asc-harness-query-find-wikis` | `$ASC_WORKSPACE/.asc_harness/resources/wikis` + `.agents/skills/asc-harness-query-find-wikis` | `$ASC_HARNESS_CACHE_DIR/wikis/` |

> **说明**：C API 头文件声明、重载、L0/L2 注释契约与 4 级索引（`apis.v1` / `asc-harness-query-find-kernel-apis`）直接随 `asc-devkit/.asc_harness/modules/apis/` 分发；跨接口编程经验、精度/性能排障模式卡、优化专题与多代硬件规格事实由本页列出的 `cannbot-knowledge` 能力提供。

## 2. 检查当前是否已就绪（零网络）

```sh
python3 .asc_harness/scripts/provider_bridge.py --status
# 检查指定工作区的实际挂载状态：
python3 .asc_harness/scripts/provider_bridge.py --status --workspace "$ASC_WORKSPACE"
```

## 3. 两种启用方式（二选一或并用）

### 方式 A：一行命令本地轻量挂接（推荐，仅拉 `cannbot-knowledge` 单仓）

无需手动克隆，也无需拉取其他 7 个算子仓。若本机已有 `cannbot-knowledge` 检出（或通过 `ASC_CANNBOT_KNOWLEDGE_ROOT` / `--cannbot-knowledge` 指定）会直接复用，否则自动浅克隆到共享 worktree，并预建 3 份本地缓存：

- **整套挂载工作区**（本仓 4 模块 + 外部 `facts`/`wikis` 双 Bundle + 全部 24 个 Skill + `.agent/skills` 兼容链接，不含 `.asc_harness/repos/` 源码链接）：

```sh
python3 .asc_harness/scripts/provider_bridge.py \
  --bootstrap \
  --workspace "$ASC_WORKSPACE" \
  --mode standalone
```

- **仅在已有工作区增量挂接/刷新外部双 Bundle**（仅挂载 `facts`/`wikis` 与 2 个外部 Query Skill，不改动本仓 4 模块与 22 个 Skill）：

```sh
python3 .asc_harness/scripts/provider_bridge.py \
  --bootstrap \
  --workspace "$ASC_WORKSPACE" \
  --mode attach
```

- **带共享源码目录链接的初始化入口**（在 `standalone` 基础上额外挂载 `.asc_harness/repos/{asc-devkit,cannbot-knowledge}`；传入 `--mode full` 可拉齐全部 8 个 CANN 共享依赖仓）：

```sh
python3 .asc_harness/scripts/init_workspace.py --workspace "$ASC_WORKSPACE" --mode minimal
```

### 方式 B：免拉仓远程只读 MCP 服务

如果不希望本地克隆 `cannbot-knowledge`，可直接在 Claude Code / Codex / OpenCode / DSH 中接入远程只读 MCP 服务：

```text
https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp
```

各客户端完整认证与配置步骤见 [README.md](../README.md#cannbot-knowledge-知识查询-mcp-接入指南)，Agent 侧自动发现与降级约定见 [AGENT_GUIDE.md](../AGENT_GUIDE.md)。
