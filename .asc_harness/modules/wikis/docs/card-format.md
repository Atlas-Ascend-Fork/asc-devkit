# 知识卡格式

一张知识卡回答一个具体问题：什么情况下会碰到、怎么判别、怎么处理、结论在什么范围内成立。卡片是给 Agent 读的，文件头的每个字段都会进入索引并影响检索和筛选，正文则要能在几次文件读取之内读完并照着做。

## 文件位置与 id

卡片路径为 `<category>/<subcategory>/<id>.md`，id 是小写字母、数字和连字符组成的短名，去掉 `.md` 后的相对路径就是卡片 id，例如 `debugging/runtime-faults/507035-plog-triage`。

- 以错误码为主要线索的卡片把错误码放在 id 开头，例如 `361001-tilingkey-funcentry-mapping`。
- id 用能看懂词义的短名，不用缩写编号。
- 分类和子分类在 `wiki.json` 的 `categories` 里定义，卡片放在哪个子分类就同时决定了它在索引里的位置。

## 文件头

frontmatter 以 `---` 开始和闭合，只使用标量、内联列表和标量块列表。列表项里出现英文逗号时用块列表写法。

| 字段 | 说明 |
| --- | --- |
| `title` | 8 到 70 个字符。写清问题和结论，让读者不看正文就知道这张卡讲什么。子分类索引以它作条目的链接文字，里面不要出现 `](` |
| `summary` | 50 到 240 个字符。两三句话说完：什么现象、原因是什么、怎么处理。检索结果显示它 |
| `use_when` | 2 到 4 条触发信号，每条 6 到 110 个字符。写读者当时能看到的东西：报错原文、日志行、命令输出、代码写法。不要复述标题和摘要。子分类索引和检索结果都显示它们，里面不要出现 `](` |
| `platforms` | 适用范围，取值见 `wiki.json` 的 `platforms`。在某平台上实际验证过这一点写进 `## 适用条件`，不要靠缩小这个字段来表达 |
| `exec_model` | 涉及的执行模型：`simd`、`simt`、`regbase`、`cube`。与执行模型无关的卡片写 `[]` |
| `scope` | 知识落在哪一层：`host`、`kernel`、`cross-core`、`toolchain`，至少一个 |
| `tags` | 3 到 12 个 `facet/value` 标签，规则见下一节 |
| `status` | 随包卡片必须是 `stable`；用户级卡片还可以用 `draft`、`deprecated` |
| `sources` | 来源列表，格式见下文 |

`platforms` 只列这张卡的知识适用的平台。机制由头文件常量或官方文档确定、在各平台都成立的，可以列多个平台，然后在 `## 适用条件` 里区分“在哪里验证过”和“只是按机制推断”。`agnostic` 留给确实与平台无关的内容。

## 标签

分面和每个分面的取值范围在 `wiki.json` 里维护。标签用于过滤和补全检索：`domain` 写卡片所属的技术领域，可以和目录同名；其余分面写正文里实际涉及的症状、机制和手法。

| 分面 | 数量 | 取值 |
| --- | --- | --- |
| `domain` | 1 到 2 | 受控，技术领域 |
| `symptom` | 0 到 3 | 受控，问题表现。`debugging` 下的卡片至少一个 |
| `mechanism` | 1 到 3 | 受控，问题或做法背后的机制 |
| `technique` | 0 到 3 | 受控，定位或解决的手法 |
| `api` | 0 到 8 | 正文里原样出现的 API、宏或环境变量名 |
| `tool` | 0 到 4 | 受控，用到的工具或日志 |
| `error` | 0 到 4 | 正文里原样出现的错误码 |

`api`、`error`、`tool` 三个分面要求正文里能找到对应的名字，否则校验不通过。词表里没有的机制或手法，先确认至少有两张卡会用到，再把它加进 `cards/wiki.json`。这个文件放在卡片树的根目录，模块的脚本和查询 Skill 都读它，不要在别处再放副本。

```yaml
tags: [domain/workspace, symptom/device-error, mechanism/workspace-reserved, technique/probe, tool/plog, error/507035]
```

## 来源

随包卡片的每一条来源写成 `仓库@提交:路径`，cannbot-knowledge 的路径相对于 `knowledge/`，workbench 的路径相对于仓库根目录：

```yaml
sources:
  - cannbot-knowledge@c3d47762cd9482933faf6f1787569cc8cd8891c2:ops/ascendc/runbooks/runtime/mte_ddr_507035_workspace_reserved_region.md
```

用户级卡片还可以写 `manual:<标识>`、`session:<标识>`、`evaluate:<标识>`，或者一个完整的 `https://` 地址。`## 来源与关联` 一节要列出每个来源文件的文件名，并用一句话说明它支持了哪部分结论。

## 正文

正文以一级标题开始，与 `title` 一致，随后按顺序包含四个二级标题，需要细分时用三级标题。

1. `## 适用条件`：什么情况下适用，在哪个平台、哪个 CANN 版本上验证过，明确不覆盖什么。
2. `## 要点`：读者要做的判断和动作。先给判别方法，再给处理办法；必要时放最短的代码或命令。
3. `## 验证与边界`：哪些结论是实测、哪些是推断，反例和失效条件，换版本后要先确认什么。
4. `## 来源与关联`：来源文件，以及相关卡片的链接。

篇幅在 25 到 200 行、14000 字节以内。`适用条件`、`要点`、`验证与边界` 三节分别至少 60、400、80 个字符。

### 关联

相关卡片用相对链接，目标必须是同一根目录下存在的卡片：

```markdown
- errcode 95 的一种常见成因见 [写 workspace 就报 507035](../host-and-tiling/507035-workspace-reserved-region.md)。
```

每张卡至少链接一张相关卡片（当 `wiki.json` 中 `limits.card_count` 下限为 `0`、处于按需增补阶段时，暂无关联卡仅报警告，不阻断索引生成）。用户级卡片引用随包卡片时写成 `shipped:<卡片 id>`，例如 `[507035 向量核异常排查](shipped:debugging/runtime-faults/507035-plog-triage)`。

### 写法

- 用中文陈述句，结论在前，证据在后。读者是在排障或调优中间停下来查卡的，先给能直接执行的东西。
- 数字、API 名、错误码、日志原文照抄来源，不四舍五入也不改写。来源里没有的结论不要补。
- 两个来源结论相反时，把两边各自成立的条件写进同一张卡，不要只留一边。
- 证据强度要写清：单次观测、未上板验证、来自文档而不是实测，都在 `## 验证与边界` 里说明。
- 不写开发和评审过程的痕迹：内部编号、路线档位、证据等级、待办事项、本机路径都不要出现。校验脚本会拦截其中大部分。
- 少用破折号和“不是……而是……”这类句式，连续的短条目合并成段落。表格适合放判别对照，不适合放叙述。

## 不放进卡片的内容

精确的 API 签名和重载由 `asc-harness-query-find-kernel-apis` 核对，卡片里只在需要时引用结论。系统性优化方法按算子族维护在 [优化专题](../optimization/index.md)，卡片记录选择条件、反例与验证办法，避免重复维护整篇代码。

## 校验与索引

`scripts/validate.py` 检查以上全部规则。改一张卡时用单卡模式：

```bash
python3 modules/wikis/scripts/validate.py --card modules/wikis/cards/debugging/runtime-faults/507035-plog-triage.md --root modules/wikis/cards
```

单卡模式把指向尚不存在卡片的链接降为警告。`index.md` 和 `catalog.json` 由 `scripts/build_index.py` 生成，流程见 [curating.md](curating.md)。
