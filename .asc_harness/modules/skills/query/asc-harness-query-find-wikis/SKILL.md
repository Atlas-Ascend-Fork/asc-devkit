---
name: asc-harness-query-find-wikis
description: 查询 Ascend C C API 知识卡和优化专题。适用于按算子族、架构和计算模式选择优化范式与 VF 范例，核对精度标准、容差和标杆，或排查构建、运行、精度与性能问题。
---

# Ascend C wikis 查询

需要工作区时，使用用户为本次任务指定的绝对路径 `$ASC_WORKSPACE`。路径未明确时先询问用户。

按问题查知识卡或优化专题，读完命中的卡片或分册再回答。不要只凭摘要作答，也不要把 wikis 当成 API 声明表或硬件规格表。

## 先选对入口

优化选型从 [优化专题索引](../../../wikis/optimization/index.md)（`$ASC_WORKSPACE/.asc_harness/resources/wikis/optimization/index.md`）进入。按目标架构和计算单元查算子族，返回候选、前提、出处及验证缺口。缺少专题时若本地已补充知识卡可查 `operator-family-routing` 卡，本地为空时转查远程 `cannbot-knowledge` MCP，不能将候选当成实测收益。

精度标准优先检查本地 `precision/verification` 卡片（如已补充 `precision/verification/precision-criterion-selection`）或通过 `cannbot-knowledge` MCP 检索。按任务契约、算子语义和输出类型返回适用判据、条件、来源及版本。正式校验器优先，依据不足时列出缺项，不自行指定阈值。

| 要解决的问题 | 入口 |
| --- | --- |
| 具名 Kernel API 的声明、重载、参数单位、调用前提 | `asc-harness-query-find-kernel-apis` |
| 按算子族和计算模式找优化范式、VF 设计范例 | 本 Skill 的优化专题 |
| 按算子语义和 dtype 确定验收口径、容差、特殊值处理 | 本 Skill 的 `precision/verification` |
| 完整可运行的算子工程、初版主模板或优化变体 | `asc-harness-query-find-samples` |
| 报错、挂起、结果不对、某个做法在什么条件下不成立、实测经验和反例、更多的性能优化参考技巧 | 本 Skill |

## 来源与优先级

两类本地索引，结构相同：

1. 随包 wikis（`shipped-wikis`）：卡片和索引位于 `$ASC_WORKSPACE/.asc_harness/resources/wikis/cards/`，随仓提供，不需要构建。当前版本随包仅保留目录骨架、`wiki.json` 词表与空索引（0 张卡），具体卡片按需新增。
2. 用户级 wikis（`user-wikis`）：通过环境变量 `ASC_USER_WIKIS_ROOT` 指定（可选），目录结构对应随包的 `cards/`，有自己的 `index.md` 和 `catalog.json`。与随包卡片分数相同时排在后面，结论冲突时以随包为准。
3. 兜底措施：本地随包和用户级卡片均未命中（或随包卡片树为空骨架）时，由客户端调用远程 `cannbot-knowledge` MCP 服务（接入配置见 [`.asc_harness/README.md`](../../../../README.md#cannbot-knowledge-知识查询-mcp-接入指南)）。本地离线脚本 `wiki_query.py` 不直接访问网络，因此 `discover` 输出中的 `fallback` 字段恒为 `fallback_not_configured`。

## 两种找法

wikis 提供两种找卡片的办法：query 用脚本按问题给全部卡片打分，travel 顺着索引逐层翻。查具体问题先用 query，需要自行探索查找知识用 travel。

| 手头的情况 | 先用哪种 |
| --- | --- |
| 有一个具体的问题：某个现象、报错，或者某个做法在什么条件下成立 | query |
| 手里有确切的字符串：错误码、API 名、宏、编译选项、日志片段 | query，加 `--match literal` |
| 想把一个子分类的卡片系统看一遍，比如写某类代码之前过一遍注意事项 | travel |
| query 命中了，想看同一子分类里的相邻卡片 | travel |
| query 没有结果 | travel：按路由表挑 1 到 2 个子分类各翻一遍 |

### query：用脚本检索

从工作区执行，脚本位于 `$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-wikis/scripts/wiki_query.py`（在 Skill 目录下运行时直接写 `scripts/wiki_query.py`）。

1. 确认问题和目标平台。知道目标平台就带上 `--platform`，平台别名见 [平台映射](references/platform-map.md)。
不猜测平台；拿不准时先不加过滤，读到卡片后按它的 `platforms` 和 `适用条件` 核对。

2. 检索：

   ```bash
   python3 "$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-wikis/scripts/wiki_query.py" search "写 workspace 就报 507035" --platform 950
   python3 "$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-wikis/scripts/wiki_query.py" search "GetUserWorkspace" --match literal
   python3 "$ASC_WORKSPACE/.agent/skills/asc-harness-query-find-wikis/scripts/wiki_query.py" search "挂起" --tag symptom/hang --exec-model simt
   ```

   - `--match text`（默认）适合用现象和机制描述提问，按覆盖率打分，低于阈值的结果不返回。
   - `--match literal` 要求查询串原样出现，覆盖标题、触发信号、正文里的标识符和正文本身，适合 API 名、宏、环境变量、日志片段。
   - 过滤参数：`--platform`、`--category`、`--subcategory`、`--exec-model`、`--scope`、`--tag`（可重复，多个为 AND）、`--source`。取值写错会直接报参数错误并列出可用值。
   - 结果多时用 `--limit` 和 `--offset` 翻页。

3. 用结果里的 `use_when`、`platforms` 和摘要对照手头的现象、报错原文或代码形态，再决定读哪张卡。

`search` 默认最多返回 8 条，按分数合并两个来源，并为用户级结果保留最多 3 个名额。返回体里的 `hits_by_source` 给出各来源的命中总数，用户级命中多时可以用 `--source user` 单独查看。

### 词表

`wiki.json` 是知识库的规则文件，分类、子分类、平台、标签的取值和卡片的约束都在里面。它和卡片、索引放在一起，位于卡片树的根目录 `$ASC_WORKSPACE/.asc_harness/resources/wikis/cards/wiki.json`。两种情况下用到它：

- **查询时不用读。** 脚本校验 `--platform`、`--category`、`--subcategory`、`--tag` 等过滤参数时读它，取值写错会在报错里列出可用值。要查平台别名时读整理成表格的 [平台映射](references/platform-map.md)。
- **往用户级 wikis 写卡片时按它取值。** 卡片放在哪个子分类、标签选哪些值、各字段的长度和数量限制，都以它为准，查法见 [卡片约定](references/card-conventions.md)。

### travel：顺着索引逐层翻

索引有两层，随仓提供，用文件工具直接读。随包的入口是 `$ASC_WORKSPACE/.asc_harness/resources/wikis/cards/index.md`；用户级的入口是 `$ASC_USER_WIKIS_ROOT/index.md`。

1. 读根索引。它是一张路由表，每个子分类一行，写明这个分类解决什么问题、子分类收录什么、有多少张卡。按手头的情形选 1 个子分类，再留 1 个备选。

2. 读子分类索引 `<分类>/<子分类>/index.md`。它列出该子分类的全部卡片，每条依次是标题、适用平台、触发信号。触发信号对得上手头情形的留 1 到 3 张，平台不符的先排除。

3. 打开卡片，核对 `适用条件`、`要点`、`验证与边界`。第一个子分类里没有对得上的，再翻备选的子分类；还没有就换 query。

优先通过这两层索引进行卡片选择，其次可以通过 grep 等方式检索，尽量不用逐个遍历卡片目录（`catalog.json` 是给机器归档的，它很大，不用读）。想用脚本拿同样的结构时，`browse <分类>/<子分类>` 返回该子分类的卡片和路径，字段更全，输出也更长。

## 判定与追问

两种找法通用。

1. **先判定，再读卡片**。触发信号对得上具体情形的才读全文；只是话题相同（提到同一个 API、同一类优化）而触发信号对不上的先放一边，平台或执行模型不符的优先级降低。读完记下哪些卡片读过、哪些点还没解决，同一条目不要反复读取。

2. **追问**。结果为空，或者读完还缺一环时，先用一句话写下还缺的事实（哪个 API 的哪种行为、在哪个平台上是否成立），再带着它查：放宽过滤条件；把已读卡片里的机制词、API 名、编译选项当作新的检索词；沿 `来源与关联` 的链接；或者读命中卡片所在子分类的索引，看相邻卡片。追问之后仍无结果，说明 wikis 没有覆盖到，不代表问题不存在。

3. **索引不可用时**。`warnings` 里出现 `user_index_missing`、`user_index_stale` 或 `catalog_invalid` 时，返回体同时带了修复命令。只是查询的话，把提示和修复命令告诉用户，不要自行重建索引；用户的意图是写入或更新个人知识卡时（例如把本次任务的经验沉淀成卡片），由你按 [卡片约定](references/card-conventions.md) 的流程校验、重建、确认索引。`shipped_index_unavailable` 表示随包索引缺失或损坏，提示用户运行 `python3 "$ASC_WORKSPACE/.asc_harness/resources/wikis/scripts/build_index.py" --write`。

## 查询技巧

- 检索词写“对象、机制、症状”的组合，例如 `DataCopyPad 32B 对齐`、`跨迭代 缓冲复用 竞争`、`undefined symbol vendor`。中文描述和英文标识符可以各试一次。
- 错误码直接作为检索词，例如 `507035`、`361001`。以错误码为主要线索的卡片，id 就以错误码开头。
- 没有给 `--platform` 时结果里会混有各平台的卡片。采用之前看卡片的 `platforms` 和 `适用条件`，不要把一个平台的实测结论直接用到另一个平台。
- 卡片里的数字都带着测量条件。涉及精确 API 签名、硬件数值或需要本机成立的性能结论时，结合接口声明、硬件规格和实测核对。

## 回答与引用

- 以读过的完整卡片为依据，给出卡片标题或 id，并说明来自随包 wikis 还是用户级 wikis。
- 说明结论依赖的平台、版本和前提，区分文档结论、推导和本机实测。
- 用户级卡片标为个人知识；与随包卡片冲突时分别说明，不静默取舍。
- 找不到时说明查了哪些来源、用了什么条件、缺的是什么，不编造答案。

参数和输出字段见 [查询说明](references/query-guide.md)。

## 交接契约

- 输入字段 问题（现象与报错原文或要核对的做法）、目标平台（可选的芯片或架构代号及其别名）、过滤条件（可选的子分类与标签等条件）、匹配方式（按描述检索或按原样字符串匹配）
- 输出字段 候选卡片（标题与 id）、专题分册（路径与章节）、来源（随包 wikis 或用户级 wikis）、命中依据（匹配字段与分数）、适用范围（卡片声明的平台与触发信号）、本机路径（卡片文件的位置）、缺口（未覆盖的问题或尚缺的条件）
- 公共契约来源 随包与用户级 wikis 的知识卡，以及卡片树根目录 `wiki.json` 里的词表
- 契约版本 随来源（随包索引 `catalog.json` 的内容指纹，或用户级索引的内容指纹）

## 独立验收

- 输入 一个具体的问题或要核对的做法，可选的目标平台和过滤条件，以及可读的卡片树（`$ASC_WORKSPACE/.asc_harness/resources/wikis/cards/`）。只读，不需要设备、算子工程或网络。
- 交付 读过的完整卡片（标题、id、来自随包还是用户级、适用平台），据此给出的结论和它成立的前提，以及还没有覆盖到的问题。用脚本检索时给出检索命令和返回的候选。
- 缺项 随包索引不可用时，提示用户运行 `python3 "$ASC_WORKSPACE/.asc_harness/resources/wikis/scripts/build_index.py" --write`。用户级索引缺失或过期时，把返回的修复命令告诉用户。检索没有结果时，说明查了哪些来源、用了什么条件、缺的是什么。
- 边界 不把 wikis 当作 API 声明表、硬件规格表。用户的意图只是查询时，不替用户重建用户级索引。不把一个平台上的实测结论直接用到另一个平台。
