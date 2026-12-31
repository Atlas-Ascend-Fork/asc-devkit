---
name: asc-harness
description: 初始化 Ascend C 算子开发工作区，查看并挂载 asc-devkit 本仓与 cannbot-knowledge 外部知识/硬件事实原子能力，以及按需接入 cannbot-knowledge 远程 MCP 服务。
---

# Ascend C 算子开发能力模块（`.asc_harness`）

本目录是 Ascend C 算子开发底层原子能力与轻量方法论 Skill 的统一入口，直接依托当前 `asc-devkit` 仓库运行，并与外部真源仓 `cannbot-knowledge` 通过声明式契约正交协同（完整本地化 CLI 与七阶段工作流由独立的 `asc-harness` 仓提供）。

## 入口导航（人 / Agent / 机器契约）

| 面向读者 | 入口文件 | 用途 |
| --- | --- | --- |
| **开发者（人侧总入口）** | `README.md`（本文件） | 全量能力版图、一行初始化/体检命令与远程 MCP 接入 |
| **Coding Agent（Agent 总入口）** | [AGENT_GUIDE.md](AGENT_GUIDE.md) | 添加到 Claude Code / Codex / OpenCode / DSH 的指令卡：4 路 Query 意图路由、状态自检与外部能力降级规则 |
| **外部知识与硬件事实能力** | [external/cannbot-knowledge.md](external/cannbot-knowledge.md) | 查看 `cannbot-knowledge` 提供的 `find-wikis`（C API/算子精品知识卡）与 `find-hardware-facts`（NPU 硬件事实）及一键挂接方式 |
| **机器契约与两仓准入规范** | [provider.json](provider.json) · [PROVIDER.md](PROVIDER.md) | 机器可读全量能力清单（本地 23 Skill + 外部 2 Skill）与 G1–G8 分层门禁说明 |

## 全量能力总览（6 大能力模块 · 25 个 Skill）

`asc-devkit/.asc_harness` 与 `cannbot-knowledge` 采用两仓正交唯一真源设计（不复制副本、不向 Git 仓提交任何派生索引）：

| 模块 | 来源仓 | 契约版本 | 职责与代表 Skill | 入口 |
| --- | --- | --- | --- | --- |
| [`modules/apis/`](modules/apis/README.md) | 本仓直供 | `apis.v1` | `asc-devkit` 只读白名单、C API 本地注释规则、4 级 FTS5 头文件索引 + SIMT 扫描（`asc-harness-query-find-kernel-apis`） | [apis/README.md](modules/apis/README.md) |
| [`modules/samples/`](modules/samples/README.md) | 本仓直供 | `samples.v1` | 去 CANNBENCH 的独立 C API 算子样例与可检索阅读面（`asc-harness-query-find-samples`） | [samples/README.md](modules/samples/README.md) |
| [`modules/tools/`](modules/tools/README.md) | 本仓直供 | `tools.v1` | 调试与性能工具访问边界及输出 JSON Schema（`modules/skills/tools/` 下 8 个原子 ToolUse Skill） | [tools/README.md](modules/tools/README.md) |
| [`modules/skills/`](modules/skills/README.md) | 本仓直供 | `skill-spec.v1` | 本仓 23 个独立 Skill（2 SDK Query + 8 ToolUse + 13 纯薄上层方法论 `design`/`debug`/`optimize`/`test`） | [skills/README.md](modules/skills/README.md) |
| `facts`（`hardware_bundle`） | `cannbot-knowledge` | `facts.v1` | 多代 NPU 硬件规格与核内指令吞吐库（47 表 + 24 视图）及原子 Query Skill `asc-harness-query-find-hardware-facts` | [external/cannbot-knowledge.md](external/cannbot-knowledge.md) |
| `wikis`（`wiki_bundle`） | `cannbot-knowledge` | `wikis.v1` | C API / Ascend C 精品知识卡、16 类算子优化/Tiling/排障专题分册及原子 Query Skill `asc-harness-query-find-wikis` | [external/cannbot-knowledge.md](external/cannbot-knowledge.md) |

更多目录浏览说明见 [modules/README.md](modules/README.md) 与 [modules/skills/query/README.md](modules/skills/query/README.md)。

## 快速开始：体检与初始化算子工作区

初始化前，Agent 先询问用户 **“请指定算子工作区的绝对路径，可以是已有工程目录或准备新建的目录。”** 如果用户已明确指定本次工作区，直接使用该路径。未收到路径前不要创建目录或拉取仓库。

### 1. 准备 `asc-devkit` 本仓并检查能力状态

如果当前尚未下载 `asc-devkit`（例如只单独拿到了本 README），先复用或浅克隆 `asc-devkit` 本仓；若已在 `asc-devkit` 仓根目录，会自动跳过克隆：

```sh
if [ ! -f ".asc_harness/scripts/init_workspace.py" ]; then
    ASC_DEVKIT_DIR="${ASC_HARNESS_SHARED:-$HOME/asc_harness}/asc-devkit"
    [ -d "$ASC_DEVKIT_DIR/.git" ] || git clone --depth=1 https://gitcode.com/cann/asc-devkit.git "$ASC_DEVKIT_DIR"
    cd "$ASC_DEVKIT_DIR"
fi

# 查看本地与外部能力就绪状态（零网络、只读）
python3 .asc_harness/scripts/provider_bridge.py --status
```

### 2. 初始化工作区（按需选择轻量模式或完整多仓模式）

在 `asc-devkit` 仓库根目录使用 Git 和 Python 3.10+ 执行（共享目录默认 `${ASC_HARNESS_SHARED:-$HOME/asc_harness}`）：

```sh
if [ -z "${ASC_WORKSPACE:-}" ]; then
    printf '请输入算子工作区的绝对路径：' >&2
    IFS= read -r ASC_WORKSPACE
fi
export ASC_WORKSPACE

# 方式 A · 轻量模式（推荐）：挂载本仓（含 repos/asc-devkit）+ 自动复用/浅克隆 cannbot-knowledge 单仓，预建 3 份缓存，挂齐全部 25 个 Skill
python3 .asc_harness/scripts/init_workspace.py --workspace "$ASC_WORKSPACE" --mode minimal

# 方式 B · 完整多仓模式：额外准备 ops-nn / ops-transformer / ops-math / ops-cv / asc-tools / cannbot-dsl 共 8 个仓的共享 worktree
python3 .asc_harness/scripts/init_workspace.py --workspace "$ASC_WORKSPACE" --mode full
```

> 也可直接调用 `provider_bridge.py --bootstrap` 按需控制挂载范围（均自动复用本地检出或仅浅克隆 `cannbot-knowledge` 单仓，且不创建 `.asc_harness/repos/` 源码链接）：
> - **整套挂载本地 4 模块 + 外部 `facts`/`wikis` 双 Bundle + 全部 25 个 Skill**（不含 `repos/`）：
>   ```sh
>   python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode standalone
>   ```
> - **仅在已有工作区挂载/刷新外部 `cannbot-knowledge` 双 Bundle 与 2 个外部 Query Skill**（不改动本仓资源与其余 23 个 Skill）：
>   ```sh
>   python3 .asc_harness/scripts/provider_bridge.py --bootstrap --workspace "$ASC_WORKSPACE" --mode attach
>   ```

初始化后的工作区布局如下（`minimal` 模式挂入 `asc-devkit` 与 `cannbot-knowledge` 2 个仓；`full` 模式挂齐全部 8 个仓）：

```text
${ASC_HARNESS_SHARED:-$HOME/asc_harness}/
├── asc-devkit/                          # 未提前 clone 时由前置命令拉取的本仓
├── modules -> <当前 asc-devkit 仓根>/.asc_harness/modules      # full 模式创建
└── repos/
    └── <仓库名>/
        ├── objects.git/                 # 本地裸仓
        └── worktrees/<完整提交号>/       # 共享源码，可保留多个版本

$ASC_WORKSPACE/
├── AGENTS.md                            # 自动同步的受管能力路由区块（保留用户已有内容）
├── .agents/
│   └── skills/
│       └── <技能名> -> ...               # 全部 25 个 Skill（23 本仓 + 2 外部 Query）平铺挂载
├── .agent/
│   └── skills -> ../.agents/skills      # 兼容目录链接
└── .asc_harness/
    ├── config/providers.json            # 两仓 Provider 装配记录
    ├── repos/                           # minimal 模式挂载 asc-devkit + cannbot-knowledge；full 模式挂载 8 仓
    ├── resources -> modules             # 兼容旧路径符号链接（不覆盖用户已有路径）
    └── modules/
        ├── apis    -> <asc-devkit>/.asc_harness/modules/apis
        ├── facts   -> <cannbot-knowledge>/knowledge/common/hardware_bundle
        ├── samples -> <asc-devkit>/.asc_harness/modules/samples
        ├── skills  -> <asc-devkit>/.asc_harness/modules/skills
        ├── tools   -> <asc-devkit>/.asc_harness/modules/tools
        └── wikis   -> <cannbot-knowledge>/knowledge/ops/ascendc/wiki_bundle
```

重复执行会复用已有检出和正确的链接，补齐缺失项，并同步 `$ASC_WORKSPACE/AGENTS.md` 中的受管能力路由区块（保留用户已有内容）；遇到用户已有非托管目录或文件冲突时自动停止并保护原内容。使用 `--mode minimal` 复用已有本地仓库时，`${ASC_HARNESS_SHARED}/repos/<仓库名>/worktrees/<完整提交号>` 直接以符号链接指向已有本地检出（不额外创建 `objects.git/`）。拉取失败时，检查对应仓库的网络和访问权限后重试（或先通过下方远程 MCP 方式接入 `cannbot-knowledge`）。

### 3. 检查装配结果

```sh
python3 .asc_harness/scripts/provider_bridge.py --status --workspace "$ASC_WORKSPACE"
ls -l "$ASC_WORKSPACE/.agents/skills/"
ls -l "$ASC_WORKSPACE/.asc_harness/modules/"
ls -l "$ASC_WORKSPACE/.asc_harness/repos/"
```

通过 `$ASC_WORKSPACE/.asc_harness/repos/<仓库名>/<完整提交号>/` 可按提交读取共享源码（`minimal` 模式含 `asc-devkit` 与 `cannbot-knowledge`，`full` 模式含全部 8 仓），算子代码和测试文件直接放在 `$ASC_WORKSPACE/` 下。

## 本地缓存约定

本目录下所有查询脚本均仅依赖 Python 3.10+ 标准库（带 `sqlite3` / FTS5），不向仓内写入临时数据库：

- **硬件事实数据库**：默认缓存至 `~/.cache/asc_harness/hardware/hardware-<指纹>.sqlite3`（可通过 `ASC_HARDWARE_DB` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖），初始化脚本会自动预建，后续首次查询若缺失也会按需构建并以只读模式打开。
- **C API 4 级头文件注释索引**：默认缓存至 `~/.cache/asc_harness/api-index/<arch>-<hash>/`（可通过 `ASC_API_INDEX_DIR` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖），初始化脚本会自动预建，查询脚本以只读模式打开并在可写环境下按头文件哈希增量刷新。
- **本地 `wikis` 派生索引缓存**：由 `cannbot-knowledge/knowledge/ops/ascendc/wiki_bundle/build_wiki_index.py` 按内容指纹构建至 `~/.cache/asc_harness/wikis/<指纹>/`（含 `catalog.json` 与 `topics.json`，可通过 `ASC_WIKIS_CACHE_DIR` 或 `ASC_HARNESS_CACHE_DIR` 覆盖），零提交进 Git 仓。
- **沙盒环境说明**：若运行在只读挂载宿主机缓存的沙盒中，初始化阶段预建好的 3 份只读派生缓存可直接查询；若沙盒完全隔离 `$HOME/.cache`（不可读也不可写），请在初始化与沙盒运行前将 `ASC_HARNESS_CACHE_DIR` 指向沙盒内可见路径（例如 `$ASC_WORKSPACE/.asc_harness/cache`）。

## cannbot-knowledge 知识查询 MCP 接入指南

通过 cannbot-knowledge 远程 MCP 服务，AI 助手可以检索昇腾和 CANN 技术资料、阅读知识卡片并引用来源。服务仅提供只读工具，客户端无需安装 `knowledge-query` Skill，也无需本地克隆 `cannbot-knowledge` 仓库。

### 1. 选择接入方式

请准备 GitCode 账号，按所用客户端选择一种认证方式。配置完成后，直接前往[第 6 节](#6-接入验证与使用)验证。

| 客户端 | 本文提供的接入方式 |
| --- | --- |
| [Claude Code（第 2 节）](#2-claude-code) | 浏览器授权（推荐）或个人访问令牌 |
| [Codex（第 3 节）](#3-codex) | 浏览器授权（推荐）或个人访问令牌 |
| [cannbot / OpenCode（第 4 节）](#4-cannbot--opencode) | 浏览器授权（推荐）或个人访问令牌 |
| [dsh（第 5 节）](#5-dshdeepseek-harness) | 通过插件或配置文件使用个人访问令牌 |

所有客户端使用同一个 Streamable HTTP 服务地址。请保留末尾的 `/mcp`。

```text
https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp
```

**浏览器授权（OAuth）**。按客户端提示登录 GitCode 并允许访问即可。

**个人访问令牌（PAT）**。可在 GitCode 账户设置中生成。使用 dsh 时按第 5 节保存令牌。其他客户端的 PAT 示例从环境变量 `GITCODE_PAT` 读取令牌。可在 Bash 中执行以下命令，按提示输入令牌并按回车键。输入时不显示字符。

```bash
read -r -s -p 'GitCode PAT> ' GITCODE_PAT && export GITCODE_PAT && printf '\n'
```

请从同一终端启动客户端。重新打开终端后需再次设置变量。配置示例中的变量引用请保留原样，勿将真实令牌提交至代码仓库。

### 2. Claude Code

首次接入时选择下方一种方式即可。切换认证方式时，先执行 `claude mcp remove cannbot-knowledge --scope user` 移除原有用户级配置。

#### 浏览器授权

```bash
claude mcp add --scope user --transport http cannbot-knowledge \
  https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp
```

启动 Claude Code，在会话中输入 `/mcp`，选择 `cannbot-knowledge` 并按提示完成 GitCode 登录授权。

#### GitCode PAT

```bash
claude mcp add --scope user --transport http cannbot-knowledge \
  https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp \
  --header 'Authorization: Bearer ${GITCODE_PAT}'
```

请保留请求头两侧的单引号，让 Claude Code 在连接时读取变量。可用 `claude mcp list` 查看连接状态。

### 3. Codex

#### 浏览器授权

```bash
codex mcp add cannbot-knowledge \
  --url https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp
```

按提示在浏览器中完成授权。若添加服务后未自动发起授权，执行 `codex mcp login cannbot-knowledge`。

#### GitCode PAT

```bash
codex mcp add cannbot-knowledge \
  --url https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp \
  --bearer-token-env-var GITCODE_PAT
```

可用 `codex mcp list` 查看服务配置。

### 4. cannbot / OpenCode

选择全局配置文件 `~/.config/opencode/opencode.jsonc` 或项目根目录下的 `opencode.json`。将所选示例中的 `cannbot-knowledge` 项加入现有 `mcp` 对象。切换认证方式时，替换该服务的整个配置项，保留其他服务。

#### 浏览器授权

```json
{
  "mcp": {
    "cannbot-knowledge": {
      "type": "remote",
      "url": "https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp",
      "enabled": true,
      "oauth": {}
    }
  }
}
```

重启客户端，按提示授权。使用 cannbot 时，也可执行以下命令发起授权并查看连接状态。

```bash
cannbot mcp auth cannbot-knowledge
cannbot mcp list
```

使用 OpenCode 时，将命令开头的 `cannbot` 替换为 `opencode`，服务名保持不变。请在运行客户端的设备上打开授权链接，点击一次“允许访问”。使用 cannbot 时，请确保本机回调端口 `19876` 空闲。

#### GitCode PAT

```json
{
  "mcp": {
    "cannbot-knowledge": {
      "type": "remote",
      "url": "https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp",
      "enabled": true,
      "oauth": false,
      "headers": {
        "Authorization": "Bearer {env:GITCODE_PAT}"
      }
    }
  }
}
```

保存后，从已设置 `GITCODE_PAT` 的终端重新启动客户端。

### 5. dsh（DeepSeek Harness）

#### 通过 cann-workbench 插件接入

已安装插件时，可在“知识库 → 添加知识库”中填写第 1 节的服务地址和 GitCode PAT。保存后直接前往[第 6 节](#6-接入验证与使用)，无需重复配置。

#### 通过配置文件接入

以下步骤适用于已启用 `mcp-manager` 和凭据服务的 dsh。`DSH_HOME` 默认为 `~/.dsh`。

**第一步，保存令牌。** 将 `<GitCode PAT>` 替换为实际令牌。

编辑 `$DSH_HOME/.credentials.yaml`。若文件已有 `refs`，只需在其中添加或更新 `GITCODE_PAT`，保留其他凭据。

```yaml
version: 1
refs:
  GITCODE_PAT: '<GitCode PAT>'
```

在 Linux 或 macOS 上，执行以下命令将文件权限设为仅属主可读写。

```bash
chmod 600 "${DSH_HOME:-$HOME/.dsh}/.credentials.yaml"
```

**第二步，配置服务。** 将 `<profile>` 替换为当前使用的配置名称，编辑 `$DSH_HOME/profiles/<profile>/cordis.patch.yml`。例如，默认目录下的 `web` 配置对应 `~/.dsh/profiles/web/cordis.patch.yml`。

**已有服务时请合并配置。** `servers` 会整体替换服务列表。若已有 `mcp-manager`，仅将下方 `cannbot-knowledge` 及其子项加入现有的 `servers`，保留其他服务。

```yaml
- id: mcp-manager
  config:
    servers:
      cannbot-knowledge:
        transport: streamable-http
        url: https://knowledge.cannbot.hicann.cn/knowledge-base-mcp/mcp
        headers:
          Authorization: 'Bearer ${credential:GITCODE_PAT}'
        enabled: true
        toolCallTimeoutMs: 120000
```

`${credential:GITCODE_PAT}` 引用前一步保存的凭证，保留原样。

### 6. 接入验证与使用

#### 验证连接

在客户端新建会话，发送以下请求。

> 请调用 cannbot-knowledge 的 `discover` 工具，列出知识卡片总数和覆盖的技术领域。

查看工具调用记录。若 `discover` 调用成功，返回卡片总数（`cards`）和领域统计（`domains`），说明服务连接、认证和索引检查均已通过。

#### 验证查询

> 请使用 cannbot-knowledge 查询 A2 平台上 DataCopyPad 的用法。请阅读相关卡片全文，说明适用条件并注明来源。

在调用记录中，可按以下步骤核对查询过程。

1. `search` 按关键词和目标平台检索候选卡片。本例的查询参数为 `{"query":"DataCopyPad","platform":["a2"]}`。
2. 有匹配结果时，Agent 将所选卡片的 `path` 传给 `read_card` 读取正文。若返回 `truncated: true`，下次调用时将 `offset` 设为上次返回的 `next_offset`，直至读完。

检索时请明确目标平台。常用平台标识包括 `a2`、`a3`、`950`、`310p`、`310b`、`910`、`kirin_x90` 和 `kirin_9030`。`agnostic` 表示内容与硬件平台无关。

#### 设置查询规则（可选）

接入后，Agent 自行决定何时调用工具。如需在回答相关问题前查询知识库，可将以下规则加入 Agent 指令。

> 回答 CANN 或昇腾技术问题前，先确认目标平台，再使用 cannbot-knowledge 检索资料。阅读相关卡片全文，核对版本和适用条件后回答，并注明来源。若未找到适用资料或工具调用失败，请明确说明。

工具参数详见 [cannbot-knowledge 源码仓库](https://gitcode.com/cann/cannbot-knowledge)中的 `mcp-server/TOOLS.md`。
