# 卡片约定

完整的格式规则见 [card-format.md](../../../../wikis/docs/card-format.md)（`.asc_harness/modules/wikis/docs/card-format.md`）。规则里用到的取值和限制在 `wiki.json` 里，它位于卡片树的根目录 `.asc_harness/modules/wikis/cards/wiki.json`。这里列查询时会用到的部分、词表的查法，以及往用户级 wikis 写卡片的流程。

## 头部字段

| 字段 | 含义 |
| --- | --- |
| `title` | 问题和结论，8 到 70 个字符。子分类索引显示它 |
| `summary` | 现象、原因、处理办法，50 到 240 个字符。检索结果显示它 |
| `use_when` | 2 到 4 条触发信号：报错原文、日志行、代码写法。检索结果和子分类索引都显示它们 |
| `platforms` | 知识适用的平台：`950`、`a2`、`a3`、`310p`、`310b`、`910`、`agnostic`。实际验证过的平台写在 `适用条件` 里 |
| `exec_model` | 涉及的执行模型：`simd`、`simt`、`regbase`、`cube`，无关时为空 |
| `scope` | 知识所在的层：`host`、`kernel`、`cross-core`、`toolchain` |
| `tags` | `facet/value`。`domain`、`symptom`、`mechanism`、`technique` 是受控词表；`api`、`error`、`tool` 的值必须在正文里出现 |
| `status` | 随包卡片都是 `stable`；用户级还可以是 `draft`、`deprecated` |
| `sources` | 来源。随包卡片是 `仓库@提交:路径`；用户级还可以写 `manual:<标识>`、`session:<标识>`、`evaluate:<标识>` 或 `https://` 地址 |

## 正文

四个固定的二级标题，按顺序：`适用条件`、`要点`、`验证与边界`、`来源与关联`。读卡片时四个都要看：`要点` 给做法，另外三节决定这个做法在当前平台上能不能用。

`来源与关联` 里的链接指向相关卡片。用户级卡片引用随包卡片时写成 `shipped:<卡片 id>`。

## 查词表

只是查询时不用读 `wiki.json`，过滤参数写错了脚本会在报错里列出可用值。写卡片时按下表查：

| 要确定什么 | 查哪一项 |
| --- | --- |
| 卡片放在哪个目录 | `categories`：每个分类的 `id`、`title`、`summary` 和它下面的 `subcategories` |
| `platforms` 的取值 | `platforms` |
| `exec_model`、`scope` 的取值和含义 | `exec_models`、`scopes` |
| 标签的分面、取值和数量 | `tag_facets` 是各分面的含义，`tag_values` 是受控分面的取值，`tag_rules` 是每个分面至少和最多几个。`api`、`tool`、`error` 的值取自正文，要求见 `evidence_facets` |
| `status` 的取值 | `statuses` |
| 标题、摘要、触发信号、标签和整张卡的长度与数量限制 | `limits`；正文三节各自的最少字数在 `min_prose_chars` |
| 不要出现的写法 | `summary_prefix_stoplist` 是摘要开头不要用的套话，`template_patterns` 是触发信号里不要用的套话，`banned_patterns` 和 `banned_regexes` 是卡片里任何位置都不要出现的内容 |

校验脚本按同一份规则检查，不合规时会指出是哪一项。

## 往用户级 wikis 写卡片

可通过环境变量 `ASC_USER_WIKIS_ROOT` 指定个人知识卡目录，目录结构对应随包的 `.asc_harness/modules/wikis/cards/`（`<分类>/<子分类>/<名字>.md`），分类和子分类用卡片树里 `wiki.json` 的 `categories` 定义的。写入流程：

1. 按格式写卡片。只写在本机验证过的结论，把验证平台和条件写进 `适用条件`。
2. 依次运行校验、重建、确认，三条都通过卡片才会被检索到：

   ```sh
   python3 .asc_harness/modules/wikis/scripts/validate.py --root "$ASC_USER_WIKIS_ROOT"
   python3 .asc_harness/modules/wikis/scripts/build_index.py --root "$ASC_USER_WIKIS_ROOT" --write
   python3 .asc_harness/modules/wikis/scripts/build_index.py --root "$ASC_USER_WIKIS_ROOT" --check
   ```

   `--write` 在写入前会做完整校验，卡片有问题时什么都不写。只改一张卡时可以用 `validate.py --card <卡片路径> --root <用户级 wikis 根>` 单独校验。

3. 重新运行 `discover`，确认 `user-wikis` 的 `cards` 数量包含新卡片。

Windows PowerShell 下把 `$ASC_USER_WIKIS_ROOT` 写成 `$env:ASC_USER_WIKIS_ROOT`，`python3` 写成 `python`。

查询脚本只读索引。用户的意图只是查询而索引过期时，把返回的修复命令告诉用户，不要替用户重建。
