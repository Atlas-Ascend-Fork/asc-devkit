# Ascend C 算子开发知识卡

本目录维护面向 Ascend C C API 算子开发的精选知识卡（wikis），位于 `.asc_harness/modules/wikis/`。它面向用 Ascend C C API 开发、调试和优化算子时遇到的具体问题：编译或运行报错、挂起、结果不对、精度不过、性能上不去，以及一个做法在什么条件下成立。每张卡回答一个可复用的问题，按固定的四节写清适用条件、做法、验证方法和边界。

wikis 与其他资料各有分工。操作流程走 Skills；API 的精确声明查 `asc-harness-query-find-kernel-apis`；按算子族的优化范式查[优化专题](optimization/index.md)；完整可运行的工程在 `.asc_harness/modules/samples`。通过 `asc-harness-query-find-wikis` 查询优化策略和精度判据。

## 优化范式

查算子族、分块、流水或 RegBase 向量函数实现时，从 [专题索引](optimization/index.md) 进入，仓内路径为 `.asc_harness/modules/wikis/optimization/index.md`。当前随包 `optimization/` 仅保留专题入口框架、编写规范与 `references/` 空目录占位，具体算子族分册、范例及验证测试脚本按需新增。用卡片搜索可定位选型原则，长篇分册按专题索引阅读，不计入卡片数。具体工程到 samples 核对，源码摘录不代表已经构建。

## 内容组织

分类按任务和问题划分，卡片都放在 `cards/` 下，和 `docs`、`scripts`、`templates` 并列，路径是 `cards/<分类>/<子分类>/<卡片>.md`。当前随包 `cards/` 仅保留目录骨架、`wiki.json` 词表与空索引，具体知识卡按需新增。

| 分类 | 子分类 | 解决什么问题 |
| --- | --- | --- |
| `environment/` | `toolchain`、`build-and-package` | SDK 和运行库找不到、算子包安装布局、链接缺库、重装后行为异常 |
| `debugging/` | `compile-errors`、`runtime-faults`、`host-and-tiling`、`diagnosis-methods` | 编译和链接报错、运行期报错与挂起、aclnn 接入与 tiling 传递故障、通用定位方法 |
| `implementation/` | `data-movement`、`memory-layout`、`sync-and-pipeline`、`compute`、`tiling-and-launch` | 搬运、内存规划、同步与流水、计算写法、tiling 与启动的具体做法 |
| `precision/` | `conversion-and-rounding`、`special-values`、`verification` | 类型转换与舍入、NaN/Inf 与溢出、golden 和比较器口径 |
| `optimization/` | `profiling`、`memory-and-cache`、`pipeline`、`compute-efficiency`、`tiling-and-dispatch` | 测量与瓶颈判定，以及搬运、流水、计算、分核四类优化做法 |
| `migration/` | `arch-differences`、`platform-capabilities` | 跨架构的接口与行为差异、平台能力边界 |

卡片 id 是相对 `cards/` 去掉 `.md` 的路径，例如 `debugging/runtime-faults/507035-plog-triage`。分类、子分类的定义和标签词表在 `cards/wiki.json`，它和卡片、索引放在一起，模块的脚本和查询 Skill 都读这一份。索引有两级：`cards/index.md` 是路由表，每个子分类一行；`cards/<分类>/<子分类>/index.md` 列出该子分类的卡片，每条是标题、适用平台和触发信号。

## 卡片格式

完整规范见 [docs/card-format.md](docs/card-format.md)，骨架见 [templates/card.md](templates/card.md)。

文件头有九个字段。`title` 和 `summary` 写问题与结论；`use_when` 列出触发这张卡的报错原文、日志行或代码写法；`platforms` 是知识适用的平台范围；`exec_model` 和 `scope` 标明涉及的执行模型（SIMD、SIMT、RegBase、Cube）和所在层（主机侧、kernel 内、核间、工具链）；`tags` 用受控分面描述领域、症状、机制和手法；`status` 和 `sources` 记录状态与来源。

正文依次是 `适用条件`、`要点`、`验证与边界`、`来源与关联` 四节。实测平台和 CANN 版本写在 `适用条件` 里；数字、API 名和错误码照抄来源；来源里没有的结论不补。

## 来源与许可

精度判据、标杆和用例覆盖查 `precision/verification`。本仓迁移的精度与优化卡以 workbench 历史提交为来源，正式验收以任务契约为准。直接引用 asc-devkit 的卡片保留原文链接。其他卡片取自开源知识库 cannbot-knowledge，固定在 `sources.json` 记录的提交。每张卡的 `sources` 写明依据的上游文件，`来源与关联` 一节列出文件名并说明它支持了哪部分结论。入库前经过筛选、合并和改写，正文与上游原文不完全相同。

cannbot-knowledge 以 CANN Open Software License Agreement Version 2.0 发布，本目录附带一份 [LICENSE](LICENSE)，随 Asc Harness 分发或再分发时请一并保留。上游文件带有版权声明时，卡片在 `来源与关联` 里保留这条声明。

## 生成物与工具

`index.md` 和 `catalog.json` 由脚本生成，不手工编辑。改动卡片后依次运行：

```bash
python3 .asc_harness/modules/wikis/scripts/validate.py --root .asc_harness/modules/wikis/cards
python3 .asc_harness/modules/wikis/scripts/build_index.py --root .asc_harness/modules/wikis/cards --write
python3 .asc_harness/modules/wikis/scripts/build_index.py --root .asc_harness/modules/wikis/cards --check
```

随包索引在开发时生成并随源码提交。如需叠加个人知识卡，可设置 `ASC_USER_WIKIS_ROOT` 指向本地目录，格式相同，用同一组脚本生成自己的 `index.md` 和 `catalog.json`。

## 查询

Agent 通过 `asc-harness-query-find-wikis` Skill 查询，有两种找法：用脚本检索（query），或者直接读两级索引逐层翻（travel）。脚本只读索引：

```bash
python3 .asc_harness/modules/skills/query/asc-harness-query-find-wikis/scripts/wiki_query.py discover
python3 .asc_harness/modules/skills/query/asc-harness-query-find-wikis/scripts/wiki_query.py browse debugging/runtime-faults
python3 .asc_harness/modules/skills/query/asc-harness-query-find-wikis/scripts/wiki_query.py search "undefined symbol" --platform 950
```

结果合并随包和用户级两个来源，分数相同时随包在前。参数见 [查询说明](../skills/query/asc-harness-query-find-wikis/references/query-guide.md)。

## 维护

哪些内容留在 cannbot-knowledge、哪些精选进本目录、各自的工程标准，以及从上游刷新和沉淀个人经验的流程，见 [docs/curating.md](docs/curating.md)。
