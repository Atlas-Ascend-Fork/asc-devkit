# Ascend C 算子开发原子能力入口（`.asc_harness` Agent 指南）

将本文件加入你的 Coding Agent（Claude Code / Codex / OpenCode / DSH）上下文后，Agent 即可感知本体系全部 **6 大能力模块（本仓 4 模块 + 外部 2 Bundle）× 25 个原子与方法论 Skill**（含本仓 `asc-devkit/.asc_harness` 直供的 23 个 Skill 与外部 `cannbot-knowledge` 提供的 2 个知识/事实 Query Skill）。

- **人侧完整指南**：[README.md](README.md) · **两仓分工与门禁**：[PROVIDER.md](PROVIDER.md)
- **机器可读能力清单**：[provider.json](provider.json) · **外部知识仓说明**：[external/cannbot-knowledge.md](external/cannbot-knowledge.md)

## 1. 先确认本仓就绪并检查能力状态

若用户仅向 Agent 提供了本文档或 `README.md`、本机尚未克隆 `asc-devkit` 仓，先执行：

```sh
if [ ! -f ".asc_harness/scripts/provider_bridge.py" ]; then
    ASC_DEVKIT_DIR="${ASC_HARNESS_SHARED:-$HOME/asc_harness}/asc-devkit"
    [ -d "$ASC_DEVKIT_DIR/.git" ] || git clone --depth=1 https://gitcode.com/cann/asc-devkit.git "$ASC_DEVKIT_DIR"
    cd "$ASC_DEVKIT_DIR"
fi
```

再执行零网络只读体检：

```sh
python3 .asc_harness/scripts/provider_bridge.py --status --json
# 若已有目标算子工作区，传入 --workspace 查看挂载状态：
python3 .asc_harness/scripts/provider_bridge.py --status --workspace "$ASC_WORKSPACE" --json
```

返回值会明确给出：
- 本地 23 个 `asc-devkit` Skill（`ready` / `mounted`）；
- 外部 2 个 `cannbot-knowledge` Query Skill（`mounted` / `checkout_ready` / `not_attached`）；
- 本地派生缓存目录（默认 `~/.cache/asc_harness/`）状态与一键补齐命令。

## 2. 完整能力意图路由表（全部 4 路底层 Query + 8 ToolUse + 13 上层方法论）

### 底层必装 Query（4 个：2 本仓 + 2 `cannbot-knowledge`）

| 查询需求 | 目标 Skill | 归属仓与契约 |
| --- | --- | --- |
| SIMD / RegBase / Cube C API 声明、重载、L0/L2 头文件注释契约、常驻规则，以及 SIMT 原生头文件原型 | [asc-harness-query-find-kernel-apis](modules/skills/query/asc-harness-query-find-kernel-apis/SKILL.md) | `asc-devkit`（`apis.v1`，本仓就绪） |
| 独立可编译的 Ascend C 算子样例与参考实现 | [asc-harness-query-find-samples](modules/skills/query/asc-harness-query-find-samples/SKILL.md) | `asc-devkit`（`samples.v1`，本仓就绪） |
| **C API / Ascend C 跨接口经验、精度/性能故障模式卡、优化与 Tiling 专题知识** | `skill:asc-harness-query-find-wikis` | `cannbot-knowledge`（`wikis.v1`，见 [external/cannbot-knowledge.md](external/cannbot-knowledge.md)） |
| **多代 NPU 硬件规格、内存层级、数据通路、dtype 支持与核内指令吞吐事实** | `skill:asc-harness-query-find-hardware-facts` | `cannbot-knowledge`（`facts.v1`，见 [external/cannbot-knowledge.md](external/cannbot-knowledge.md)） |

### 底层原子 ToolUse（8 个，均在本仓 `modules/skills/tools/`）

`audit-capi-sync` · `check-npu` · `compute-roofline` · `disassemble-device-code` · `generate-msopprof-report` · `profile-npu` · `simulate-npu` · `verify-precision`（均带 `asc-harness-tools-` 前缀，详见 [modules/skills/README.md](modules/skills/README.md)）。

### 上层薄方法论 Skills（13 个，均在本仓 `modules/skills/{design,debug,optimize,test}/`）

- `design`：`estimate-performance`、`plan-simt-kernel`、`plan-tiling`
- `debug`：`diagnose-precision`、`diagnose-runtime-fault`、`diagnose-compile-fault`
- `optimize`：`diagnose-performance`、`overlap-data-transfers`、`specialize-kernel-constants`、`tune-loop-unrolling`、`tune-small-shape-tiling`、`tune-vf-boundaries`
- `test`：`validate-operator`

## 3. 外部 Query Skill 未挂载时的标准处理与优雅降级

本仓上层 Skill 与 `find-kernel-apis` 会通过逻辑 URI（`skill:asc-harness-query-find-wikis`、`skill:asc-harness-query-find-hardware-facts`）引用 `cannbot-knowledge` 能力。若当前会话本地尚未挂载这两个外部 Skill，严格按以下顺序处理（禁止凭记忆编造硬件参数或跨接口约束）：

1. **优先走远程只读 MCP（免拉仓）**：若当前 Agent 环境已接入 `cannbot-knowledge` MCP（`https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp`），直接调用其 `search` / `read_card` 工具按目标平台（如 `950`、`a2`、`a3`）检索并引用出处。
2. **引导一键本地挂接（仅拉 `cannbot-knowledge` 单仓）**：若 MCP 也未配置，明确向用户说明缺少 `cannbot-knowledge` 本地能力，并按工作区状态给出单行补齐命令：
   ```sh
   # 新建或整套挂载工作区（本仓 4 模块 + 外部 facts/wikis + 全部 25 个 Skill，预建 3 份缓存，不创建 repos/ 链接）：
   python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode standalone

   # 若工作区已挂载本仓资源，只需增量挂接/刷新外部 facts/wikis 与 2 个外部 Query Skill：
   python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode attach
   ```
   （若同时需要挂载 `.asc_harness/repos/{asc-devkit,cannbot-knowledge}` 共享源码链接，执行 `python3 .asc_harness/scripts/init_workspace.py --workspace "$ASC_WORKSPACE" --mode minimal`；如需挂齐全部 8 个 CANN 共享依赖仓，改为 `--mode full`。）
3. **如实标注缺项**：在外部能力未就绪前，仅基于本仓可验证的头文件注释与样例作答，并在回复中明确列出因缺少 `wikis.v1` / `facts.v1` 尚未核对的项目。

## 4. 工作区与只读纪律

- 初始化工作区前，如用户尚未指定 `$ASC_WORKSPACE`，先询问其期望的算子工作区绝对路径。
- 所有本地派生缓存（`api-index`、`hardware.sqlite3`、`wikis`）均写入 `~/.cache/asc_harness/`（可通过 `ASC_HARNESS_CACHE_DIR` 覆盖），绝不修改上游 SDK 源码，也不向 Git 仓写入缓存或临时数据库。
- 跨包只调用公开 Skill 入口（`skill:<id>`），不直接读取他包内部 `scripts/` 或 `references/`；完整本地化 CLI 与七阶段工作流由独立的 `asc-harness` 仓提供。
