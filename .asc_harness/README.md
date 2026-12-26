---
name: asc-harness
description: 初始化 Ascend C 算子开发工作区，挂载共享源码和专业技能，查找算子开发模块，并按需接入 cannbot-knowledge 远程 MCP 服务。
---

# Ascend C 算子开发能力模块（`.asc_harness`）

本目录提供 Ascend C 算子开发能力模块，直接依托当前 `asc-devkit` 仓库运行。

## 初始化算子开发工作区

初始化前，Agent 先询问用户 **“请指定算子工作区的绝对路径，可以是已有工程目录或准备新建的目录。”** 如果用户已明确指定本次工作区，直接使用该路径。未收到路径前不要创建目录或拉取仓库。

将用户指定的完整路径作为 `ASC_WORKSPACE` 传给初始化命令。直接在该目录下创建 `.agent/` 和 `.asc_harness/`，不追加子目录。共享目录默认为 `$HOME/asc_harness`（可通过 `ASC_HARNESS_SHARED` 覆盖；本地仓库扫描根目录默认 `$HOME`，可通过 `ASC_HARNESS_HOME` 覆盖），工作区可以位于其他位置。

```text
${ASC_HARNESS_SHARED:-$HOME/asc_harness}/
├── modules -> <当前 asc-devkit 仓根>/.asc_harness/modules
└── repos/
    └── <仓库名>/
        ├── objects.git/                 # 本地裸仓
        └── worktrees/<完整提交号>/       # 共享源码，可保留多个版本

$ASC_WORKSPACE/
├── .agent/
│   └── skills/
│       └── <技能名> -> ../../.asc_harness/resources/skills/<分类>/<技能名>
└── .asc_harness/
    ├── repos/
    │   └── <仓库名> -> ${ASC_HARNESS_SHARED:-$HOME/asc_harness}/repos/<仓库名>/worktrees
    └── resources/
        ├── apis    -> ${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/apis
        ├── facts   -> <cannbot-knowledge>/knowledge/common/hardware_bundle
        ├── samples -> ${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/samples
        ├── skills  -> ${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/skills
        ├── tools   -> ${ASC_HARNESS_SHARED:-$HOME/asc_harness}/modules/tools
        └── wikis   -> <cannbot-knowledge>/knowledge/ops/ascendc/wiki_bundle
```

1. **准备共享模块**。将 `modules` 链接到当前开发仓，保留模块内的分类目录。
2. **准备依赖源码**。优先复用共享目录中已有的提交和裸仓。缺少时，在 `${ASC_HARNESS_HOME:-$HOME}` 下查找远端仓库名匹配的 Git 仓库（无 origin 时按目录名匹配，跳过共享目录本身），使用本地已提交的 `HEAD`。只有本地没有对应仓库时才从 `https://gitcode.com/cann/<仓库名>.git` 拉取默认分支。依赖仓中的 `asc-devkit` 供按版本查阅，模块始终来自当前开发仓。
3. **创建工作区**。每个仓库、每个模块各建一个链接。所有含 `SKILL.md` 的技能按名称平铺到 `.agent/skills/`，例如 `.agent/skills/asc-harness-query-find-wikis`。分类层级只保留在 `resources/skills/` 中。
4. **预建本地派生缓存**。通过 `.asc_harness/scripts/provider_bridge.py` 统一调用 `asc-devkit`（`header_index.py build`）与 `cannbot-knowledge` 双自包含 Bundle（`hardware_bundle/build_db.py`、`wiki_bundle/build_wiki_index.py`），将 3 份本地派生缓存（`api-index`、统一 `hardware.sqlite3`、`wikis/catalog.json & topics.json`）预先构建到 `$ASC_HARNESS_CACHE_DIR`（默认 `~/.cache/asc_harness/`，兼容 `ASC_DEVKIT_CACHE_DIR`），绝不向 Git 仓提交任何派生索引。

### 执行初始化

在 `asc-devkit` 仓库根目录使用 Git 和 Python 3.10+ 执行。Agent 将本次用户指定的路径传入环境变量 `ASC_WORKSPACE`，不要沿用其他任务的值。手动执行时，未设置该变量会提示输入。后续检查与 Skill 命令使用同一个变量，切换终端时需重新导出本次路径。

```sh
if [ -z "${ASC_WORKSPACE:-}" ]; then
    printf '请输入算子工作区的绝对路径：' >&2
    IFS= read -r ASC_WORKSPACE
fi
export ASC_WORKSPACE
python3 - <<'PY'
import os
import re
import subprocess
import sys
from pathlib import Path

home = Path(os.environ.get("ASC_HARNESS_HOME") or Path.home()).expanduser().resolve()
shared = Path(os.environ.get("ASC_HARNESS_SHARED") or (home / "asc_harness")).expanduser().resolve()
value = os.environ.get("ASC_WORKSPACE", "")
if not Path(value).is_absolute():
    raise SystemExit("请提供工作区的绝对路径")
workspace = Path(value).resolve()
if workspace.exists() and not workspace.is_dir():
    raise SystemExit(f"工作区路径已被文件占用 {workspace}")
modules = shared / "modules"
repos = shared / "repos"
names = ("ops-nn", "ops-transformer", "ops-math", "ops-cv",
         "asc-devkit", "asc-tools", "cannbot-knowledge", "cannbot-dsl")

def link(path, target, *, relative=False):
    if not target.is_dir():
        raise SystemExit(f"缺少目录 {target}")
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink() and path.resolve() == target.resolve():
        return
    if path.exists() or path.is_symlink():
        raise SystemExit(f"路径冲突，请检查 {path}")
    path.symlink_to(os.path.relpath(target, path.parent) if relative
                    else target, target_is_directory=True)

def git_value(path, *args):
    result = subprocess.run(["git", "-C", path, *args], capture_output=True, text=True)
    return result.stdout.strip() if result.returncode == 0 else ""

# 1. 建立共享模块入口。
link(modules, Path.cwd() / ".asc_harness/modules")
repos.mkdir(parents=True, exist_ok=True)

# 2. 查找本地检出，不扫描共享目录、Git 对象库和已发现仓库的源码。
local = {}
if home.is_dir():
    for directory, dirs, _ in os.walk(home):
        path = Path(directory)
        if path == shared:
            dirs.clear()
            continue
        dirs.sort()
        if not (path / ".git").exists() and not (
                (path / "HEAD").is_file() and (path / "objects").is_dir()):
            continue
        dirs.clear()
        url = git_value(path, "remote", "get-url", "origin").removesuffix(".git")
        name = url.rsplit("/", 1)[-1] if url else path.name.removesuffix(".git")
        if name in names and git_value(path, "rev-parse", "--verify", "HEAD"):
            local.setdefault(name, path)

for name in names:
    root = repos / name
    trees = root / "worktrees"
    bare = root / "objects.git"
    trees.mkdir(parents=True, exist_ok=True)
    if any(re.fullmatch("[0-9a-f]{40}", p.name) and (p / ".git").exists()
           and git_value(p, "rev-parse", "HEAD") == p.name for p in trees.iterdir()):
        continue
    if not bare.exists():
        source = local.get(name, f"https://gitcode.com/cann/{name}.git")
        print(f"准备 {name}，来源 {source}", flush=True)
        subprocess.run(["git", "clone", "--bare", "--depth=1", "--no-local",
                        str(source), bare], check=True)
    commit = git_value(bare, "rev-parse", "--verify", "HEAD^{commit}")
    if not commit:
        raise SystemExit(f"无法读取提交，请检查 {bare}")
    subprocess.run(["git", "-C", bare, "worktree", "add", "--detach",
                    trees / commit, commit], check=True)

# 3. 挂载本仓模块和依赖源码，再通过 provider_bridge 挂载 cannbot-knowledge 的 hardware_bundle/wiki_bundle 与 2 个原子 Query Skill。
resources = workspace / ".asc_harness/resources"
for name in ("apis", "samples", "skills", "tools"):
    link(resources / name, modules / name)
for name in names:
    link(workspace / ".asc_harness/repos" / name, repos / name / "worktrees")
for entry in sorted((resources / "skills").glob("*/*/SKILL.md")):
    link(workspace / ".agent/skills" / entry.parent.name, entry.parent, relative=True)

# 4. 预建 C API 4 级头文件索引；若本地存在 cannbot-knowledge，则自动经 provider_bridge 挂载 facts/wikis 与预建缓存。
subprocess.run(
    [sys.executable, str(modules / "apis/comments/scripts/header_index.py"),
     "build", "--sdk-root", str(Path.cwd())],
    check=True,
)
ck_trees = sorted((repos / "cannbot-knowledge" / "worktrees").iterdir())
if ck_trees and (ck_trees[0] / "knowledge/common/hardware_bundle/bundle.json").is_file():
    subprocess.run(
        [sys.executable, str(Path.cwd() / ".asc_harness/scripts/provider_bridge.py"),
         "--cannbot-knowledge", str(ck_trees[0]),
         "--workspace", str(workspace), "--mode", "attach"],
        check=True,
    )
PY
```

重复执行会复用已有检出和正确的链接，补齐缺失项。遇到链接冲突时保留原内容并停止。拉取失败时，检查对应仓库的网络和访问权限后重试。

### 检查结果

```sh
ls -l "${ASC_HARNESS_SHARED:-$HOME/asc_harness}/"
ls -l "$ASC_WORKSPACE/.agent/skills/"
ls -l "$ASC_WORKSPACE/.asc_harness/resources/"
ls -l "$ASC_WORKSPACE/.asc_harness/repos/"
ls "$ASC_WORKSPACE/.asc_harness/repos/ops-nn/"
```

最后一条命令列出 `ops-nn` 的可用提交号。通过 `$ASC_WORKSPACE/.asc_harness/repos/<仓库名>/<完整提交号>/` 读取共享源码，算子代码和测试文件直接放在 `$ASC_WORKSPACE/` 下。

## 模块导航

`asc-devkit/.asc_harness` 承载 `APIs`（`apis.v1`）、`Samples`（`samples.v1`）、`Tools` 契约及上层 Skills（`design`/`debug`/`optimize`/`test`）；硬件事实与垂域精品知识库及其原子 Query Skill 由 `cannbot-knowledge` 垂域 Bundle 唯一提供，通过 [`scripts/provider_bridge.py`](scripts/provider_bridge.py) 在工作区装配（分工契约见 [`PROVIDER.md`](PROVIDER.md) 与 [`provider.json`](provider.json)）。

| 模块目录 | 职责 | 入口文档 |
| --- | --- | --- |
| [`modules/apis/`](modules/apis/README.md) | `asc-devkit` 只读访问清单、C API 本地注释规则与 4 级头文件索引 | [apis/README.md](modules/apis/README.md) |
| [`modules/samples/`](modules/samples/README.md) | C API 算子样例与可检索阅读面 | [samples/README.md](modules/samples/README.md) |
| [`modules/skills/`](modules/skills/README.md) | 本仓独立专业技能（SDK `query` / `tools` / `design` / `debug` / `optimize` / `test`）与 `skill-spec.json` 准入规范 | [skills/README.md](modules/skills/README.md) |
| [`modules/tools/`](modules/tools/README.md) | 调试与性能调优工具（`asc-tools` / `msprof`）的访问边界与输出 JSON Schema | [tools/README.md](modules/tools/README.md) |
| `cannbot-knowledge/{hardware_bundle,wiki_bundle}` | 对称扁平自包含 Bundle：统一硬件事实与核内指令吞吐库（47 表 + 24 视图）、垂域精品 `wikis` 卡与本地缓存引擎及各自同仓维护的原子 Query Skill | [PROVIDER.md](PROVIDER.md) |

## 本地缓存约定

本目录下所有查询脚本均仅依赖 Python 3.10+ 标准库（带 `sqlite3` / FTS5），不向仓内写入临时数据库：

- **硬件事实数据库**：默认缓存至 `~/.cache/asc_harness/hardware/hardware-<指纹>.sqlite3`（可通过 `ASC_HARDWARE_DB` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖），初始化脚本会自动预建，后续首次查询若缺失也会按需构建并以只读模式打开。
- **C API 4 级头文件注释索引**：默认缓存至 `~/.cache/asc_harness/api-index/<arch>-<hash>/`（可通过 `ASC_API_INDEX_DIR` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖），初始化脚本会自动预建，查询脚本以只读模式打开并在可写环境下按头文件哈希增量刷新。
- **本地 `wikis` 派生索引缓存**：由 `cannbot-knowledge/knowledge/ops/ascendc/wiki_bundle/build_wiki_index.py` 按内容指纹构建至 `~/.cache/asc_harness/wikis/<指纹>/`（含 `catalog.json` 与 `topics.json`，可通过 `ASC_WIKIS_CACHE_DIR` 或 `ASC_HARNESS_CACHE_DIR` 覆盖），零提交进 Git 仓。
- **沙盒环境说明**：若运行在只读挂载宿主机缓存的沙盒中，初始化阶段预建好的 3 份只读派生缓存可直接查询；若沙盒完全隔离 `$HOME/.cache`（不可读也不可写），请在初始化与沙盒运行前将 `ASC_HARNESS_CACHE_DIR` 指向沙盒内可见路径（例如 `$ASC_WORKSPACE/.asc_harness/cache`）。

## cannbot-knowledge 知识查询 MCP 接入指南

通过 cannbot-knowledge 远程 MCP 服务，AI 助手可以检索昇腾和 CANN 技术资料、阅读知识卡片并引用来源。服务仅提供只读工具，客户端无需安装 `knowledge-query` Skill。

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
