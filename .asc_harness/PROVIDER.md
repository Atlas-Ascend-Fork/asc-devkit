# 两仓正交架构与 Skill 准入规范（`asc-devkit/.asc_harness` × `cannbot-knowledge`）

Ascend C Harness 采用 **`asc-devkit/.asc_harness`** 与 **`cannbot-knowledge`**（`knowledge/common/hardware_bundle/` + `knowledge/ops/ascendc/wiki_bundle/`）两仓正交解耦设计：本仓已彻底移除重复的 `modules/facts/`、`modules/wikis/` 与对应的 2 个知识/事实 Query Skill 副本，不再在 Git 仓中提交任何 `catalog.json` 或 `*.sqlite3`。

## 1. 两仓唯一真源矩阵

| 仓库 | 唯一负责模块（数据 + 索引 + 查询同仓） | 归属 Skills | 本地派生缓存（不进 Git） |
| --- | --- | --- | --- |
| **`asc-devkit/.asc_harness/`** | • `APIs`（`apis.v1`：头文件注释规则 + 4 级索引 + SIMT 扫描）<br>• `Samples`（`samples.v1`：去 CANNBENCH 算子样例索引，后续收敛至 `examples/`）<br>• `Tools`（`modules/tools/schemas/` 结构化输出契约） | • SDK 原子 Query（2 个）：`find-kernel-apis`、`find-samples`<br>• 原子 `ToolUse`（9 个）：`audit-capi-sync`、`check-npu`、`compute-roofline`、`disassemble-device-code`、`generate-msopprof-report`、`migrate-dsl-kernel`、`profile-npu`、`simulate-npu`、`verify-precision`<br>• 纯薄上层方法论 Skills（12 个）：`design/*`(3)、`debug/*`(2)、`optimize/*`(6)、`test/*`(1)（全部 ≤ 100 行、0 `references/`、0 `scripts/`、0 `workflows/`、0 `patterns/`，统一经 `skill:<id>` 调用底层） | `$ASC_HARNESS_CACHE_DIR/api-index/` |
| **`cannbot-knowledge`**<br>(`knowledge/common/hardware_bundle/`) | • `Hardware`（`facts.v1`：跨组件公共扁平自包含包；47 张规范化窄表 + 24 视图，已统一吸收核内指令吞吐与端口参数，按主体拆 4 张规格表、按语义拆 5 张类型表；`build_db.py` / `query.py`） | • 硬件事实原子 Query（1 个）：`find-hardware-facts`（单一脚本 `hardware_query.py`） | `$ASC_HARNESS_CACHE_DIR/hardware/` |
| **`cannbot-knowledge`**<br>(`knowledge/ops/ascendc/wiki_bundle/`) | • `Wikis`（`wikis.v1`：扁平自包含包；315 张 N1–N7 规范原生精品卡 `cards/` + 16 专题族深度分册 `topics/{optimization,tiling,diagnosis}/` + `build_wiki_index.py` / `wiki_query.py` + 远程 MCP 兜底） | • 精品知识原子 Query（1 个）：`find-wikis` | `$ASC_HARNESS_CACHE_DIR/wikis/`（`catalog.json` / `topics.json`） |

## 2. 分布式准入门禁（防退化与防回流）

两仓共享同一份声明式规范 [`contracts/skill-spec.json`](contracts/skill-spec.json)（与 `cannbot-knowledge/knowledge/common/skill-spec.json` 两仓两份保持 SHA-256 严格一致；`cannbot-knowledge` 内 `knowledge/common/hardware_bundle/` 与 `knowledge/ops/ascendc/wiki_bundle/` 共用该单一文件）：

- **本仓 PR 门禁**（离线零网络依赖）：
  ```bash
  python3 .asc_harness/scripts/check_layering.py --json
  ```
  自动校验：实体目录与分类归属、离线动宾命名（`asc-harness-<分类>-<动词>-<宾语>`、禁介词/停用词）、Frontmatter、`Upper → Base` 单向拓扑（`skill:<id>` 解析外部 Query 白名单）、`## 交接契约` 与 `## 独立验收` 四字段、链接可达、零 workflow 耦合、上层纯薄预算（`<= 100 行`、`0 references/`、`0 scripts/`、`0 workflows/`、`0 patterns/`）、非 `query/` Skill 禁止直连 `hardware_bundle`/`api-index` SQLite、以及**硬性拦截 `modules/facts`、`modules/wikis`、`*.sqlite3`、`catalog.json`、`modules-lock.json` 回流本仓**。
- **知识仓双 Bundle 门禁**（已挂入 `cannbot-knowledge` 的 `evals/test_documentation.py` / `bash check.sh`）：
  ```bash
  python3 knowledge/common/hardware_bundle/check_bundle.py --json
  python3 knowledge/ops/ascendc/wiki_bundle/check_bundle.py --json
  ```
- **两仓跨仓集成门禁**（校验两仓 `skill-spec.json` 哈希一致、双 Bundle 零重复副本、全局 Skill 零重名、契约版本对齐与 3 份本地缓存构建）：
  ```bash
  python3 .asc_harness/scripts/check_layering.py \
    --cannbot-knowledge /path/to/cannbot-knowledge \
    --cache-dir /tmp/asc_harness_cache \
    --json
  ```

## 3. 与 `codex/asc-harness`（`asc-harness install` / `init` / `wf` / `eval`）回合对接清单

经真实 Ascend950DT + DSH 端到端联调实测，当 `flyingXLB/asc-devkit:codex/asc-harness` 正式回合本仓时，需在 CLI 与工作流底座侧落地以下 5 处适配（及 2 项实测发现的体验改进）：
1. `harness/repositories.json`：纳入 `cannbot-knowledge`（`kind: head`）；
2. `harness/skill_dependencies.py`：读取 `provider.json` 的 `external_providers.*.modules.*.skill`，放行跨仓 `skill:<id>` Query 契约（否则 `install.sh` 的 `validate_checkout` 会报 `unknown Skill call`）；
3. `harness/install.py`：`prepare_hardware_database` 优先调用 `scripts/provider_bridge.py --cannbot-knowledge <path> --cache-dir <cache_dir>` 统一预建 `api-index`、`hardware_bundle` SQLite 与 `wiki_bundle` 缓存，不再强依赖本仓 `modules/facts/hardware/build_db.py`；
4. `harness/workspace.py`：将 `facts`/`wikis` 资源链接解析至 `cannbot-knowledge/{hardware_bundle,wiki_bundle}`，并将 2 个外部 Query Skill 经 `../../.asc_harness/resources/{facts,wikis}/skills/...` 挂入 `.agents/skills/` 且被 `sync_skills` 登记识别；
5. `harness/workflow_engine.py`、`modules/workflow/operator_dev_opt/{optimization.md,scripts/eval_candidate.py,scripts/hardware_probe.py}`：将 `capi_sync_audit.py` 路径更新为 `tools/asc-harness-tools-audit-capi-sync/scripts/capi_sync_audit.py`，并将优化专题路径更新为 `resources/wikis/topics/optimization/references`；
6. **端到端实测附加建议**：① `wf lock-oracle` / `remote.py` 的远端 `python3` 调用需统一先 `source --activation-file`（避免远端默认 `/usr/bin/python3` 缺 `torch`/`numpy` 导致重复排障）；② `asc-harness eval` 建议原生支持直接读取 DSH 0.2.2+ 持久化的 `.zstd` 压缩会话（`session.v4.jsonl.zstd`）。
