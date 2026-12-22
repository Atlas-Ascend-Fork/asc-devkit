# 查询说明

脚本是 `scripts/wiki_query.py`，只读，只用 Python 标准库。默认输出一行紧凑 JSON；`--format pretty` 输出带缩进的 JSON，`--format text` 输出给人看的简表。

退出码：`0` 查询完成（包括零命中和用户级索引不可用），`1` 随包索引不可用、路径不存在或内部错误，`2` 参数错误。出错时返回体里 `ok` 为 `false`，`error` 带 `code`、`message`，参数错误时还有可用取值。

## 通用选项

选项写在子命令之后。

| 选项 | 说明 |
| --- | --- |
| `--workspace PATH` | 工作区根目录或源码仓根目录。省略时从当前目录向上查找 `.asc_harness/resources/wikis/cards` 或 `.asc_harness/modules/wikis/cards` |
| `--format json\|pretty\|text` | 输出格式，默认 `json` |

来源定位：随包 wikis 优先读 `ASC_WIKIS_HOME`，其次按脚本相对路径定位同仓 `.asc_harness/modules/wikis/cards`；用户级 wikis 由可选环境变量 `ASC_USER_WIKIS_ROOT` 指定。

过滤参数用的词表（平台和别名、分类、子分类、标签取值、执行模型、scope）读的是随包卡片树根目录下的 `wiki.json`，和卡片、索引放在一起，所以 Skill 只依赖卡片树。

## 索引结构

两个来源的索引都由 `build_index.py` 生成，两级：

| 文件 | 内容 | 随包体积 |
| --- | --- | --- |
| `<根>/index.md` | 路由表。每个子分类一行：所属分类和它解决什么问题、子分类收录什么、卡片数 | 约 3,000 字符 |
| `<根>/<分类>/<子分类>/index.md` | 该子分类的全部卡片。每条是卡片标题、适用平台、触发信号（文件头里的 `use_when`） | 中位数约 2,500 字符，最大的子分类约 11,000 字符 |

Skill 里的 travel 就是用文件工具读这两级索引：先在路由表里选子分类，再在子分类索引里按触发信号挑卡片。`browse` 返回同样的结构，字段更全，输出也更长。`catalog.json` 是给脚本用的完整文件头，体积大，不要用文件工具读。

## `discover`

```sh
python3 .asc_harness/modules/skills/query/asc-harness-query-find-wikis/scripts/wiki_query.py discover
```

返回 `sources` 和 `categories`。`sources` 固定三项：`shipped-wikis`、`user-wikis`、`fallback`，每项有 `available`，可用时带 `cards` 和内容指纹 `fingerprint`，不可用时带 `reason`，用户级索引问题还带 `repair`。`categories` 是两个来源合并后的分类列表，每个分类带 `title`、`summary`、`count`、分来源的 `counts` 和它的 `children`（子分类的 `id`、`title`、`summary`、`count`）。

## `browse [PATH]`

```sh
python3 .../wiki_query.py browse
python3 .../wiki_query.py browse debugging
python3 .../wiki_query.py browse debugging/runtime-faults --source user --limit 10 --offset 10
```

- 不带路径：返回分类，同 `discover` 的 `categories`。
- `<分类>`：返回该分类的子分类（`kind: subcategory`，带路由摘要和卡片数）。
- `<分类>/<子分类>`：返回卡片（`kind: card`）。

卡片条目的字段：`source`、`id`、`title`、`summary`、`use_when`、`platforms`、`exec_model`、`scope`、`tags`、`status`、`local_path`。`--limit` 默认 30（1 到 200），`--offset` 分页，`truncated` 表示还有后续条目。

## `search QUERY`

```sh
python3 .../wiki_query.py search "UB bank conflict" --platform 950 --limit 5
python3 .../wiki_query.py search "DataCopyExtParams" --match literal --category implementation
python3 .../wiki_query.py search "挂起" --tag symptom/hang --exec-model simd --scope kernel
```

| 选项 | 说明 |
| --- | --- |
| `--platform` | 目标平台或别名，见 [平台映射](platform-map.md)。卡片 `platforms` 含该平台或 `agnostic` 时保留；写 `agnostic` 只返回与平台无关的卡片 |
| `--category`、`--subcategory` | 精确过滤；`--subcategory` 可以写 `runtime-faults` 或 `debugging/runtime-faults` |
| `--exec-model` | `simd`、`simt`、`regbase`、`cube`，可重复，多个为 OR |
| `--scope` | `host`、`kernel`、`cross-core`、`toolchain`，可重复，多个为 OR |
| `--tag` | `facet/value`，可重复，多个为 AND。受控分面的取值必须在词表里；`api/`、`error/` 任意，`error/` 的值是错误码 |
| `--source` | `auto`（默认，两个来源合并）、`shipped`、`user` |
| `--match` | `text`（默认）或 `literal` |
| `--full-text` | 只对 `text` 有效，把正文也纳入打分。会读取候选卡片的正文，较慢 |
| `--limit`、`--offset` | 默认 8 条，`--limit` 范围 1 到 50 |
| `--include-deprecated` | 包含 `deprecated` 卡片，默认排除 |

打分方式：查询被切成小写单词和中文双字，去掉语法虚词后，按每个词在卡片各字段里的命中情况计分。标题权重最高，其次是触发信号和正文标识符，再次是标签和摘要；加 `--full-text` 时正文按最低权重计入。罕见的词权重更高，得分近似于“查询里有多大比例被这张卡覆盖”，没有任何卡片包含的词不参与打分。低于 0.2 或不到最高分 40% 的结果不返回。

结果按分数合并两个来源，同分时命中字段多的卡片在前，再同分时随包在前；`source_choice` 为 `auto` 时，前若干名里给用户级结果保留最多 3 个位置，被提上来的条目在 `match_fields` 里带 `source_quota`。每条结果有 `rank`、`score`、`match_fields` 以及与 `browse` 相同的卡片字段。

返回体的 `hits_by_source` 是过滤后各来源的命中总数，`truncated` 表示没有全部返回。

## 用户级索引状态

| `reason` | 含义 |
| --- | --- |
| `user_wikis_not_installed` | 未设置 `ASC_USER_WIKIS_ROOT`，或对应用户目录不存在 |
| `user_wikis_empty` | 用户目录里没有卡片，正常状态 |
| `user_index_missing` | 有卡片但没有 `catalog.json` 或 `index.md` |
| `user_index_stale` | 索引与卡片文件不一致：卡片改过、增删过，或者索引是旧格式 |
| `catalog_invalid` | `catalog.json` 不是合法的当前格式 |

前两种不产生告警。后三种会在 `warnings` 里出现，并在 `sources` 的 `repair` 里给出修复命令。修复命令执行的是用户级卡片的校验、重建和确认，见 [卡片约定](card-conventions.md)。
