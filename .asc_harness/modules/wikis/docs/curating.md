# wikis 内容精选与维护

本文说明 Ascend C 算子开发的知识分别放在哪里，什么内容可以精选进本目录，以及入库要满足的标准和流程。

## 知识放在哪里

Ascend C 算子开发相关的技能与知识按职责分层维护：

| 位置 | 回答什么 | 内容 |
| --- | --- | --- |
| Asc Harness Skills（`.asc_harness/modules/skills/`） | 怎么做 | 原子技能层。各领域的开发流程 Skill、结构化查询与参考契约 |
| cannbot-knowledge | 依据什么做 | 上游公共知识库。覆盖 Ascend C、PyPTO、TileLang、Triton 等语言，以及算子、模型、图、Runtime 等场景。每张卡保留现象、根因、处理和当时的证据，也有概念讲解和 API 参考 |
| 本目录（Asc Harness wikis） | 遇到具体问题怎么办 | 从 cannbot-knowledge 精选的知识与本仓沉淀的资料，只服务用 C API 开发算子的 Agent，按便于检索的固定格式改写 |

使用顺序是，能从 Asc Harness 随包的 `asc-harness-query-find-*` 查询 Skill 或各类开发 Skill 得到精确查找结果和操作流程的查 Skill；需要判别信号、处理步骤和适用条件的查 wikis；要了解原理，或要找 wikis 没有覆盖的主题，回到 cannbot-knowledge 的原文。

## 什么内容精选进 wikis

一张上游文档要同时满足下面几条，才改写成随包卡片。

1. **范围**：与 Ascend C C API 算子开发直接相关，包括 aclnn 接入与 tiling、kernel 实现、编译与运行环境、精度验证、性能优化、跨架构迁移。DSL、PyPTO、TileLang、Triton 的内容，以及模型、图编译、Runtime 领域的内容不收。
2. **问题导向**：回答“遇到某个问题时怎么办”，给出判别信号、处理办法、适用条件和验证方法。讲原理、教入门、介绍编程模型的内容留在上游。
3. **Skill 没有覆盖**：API 的声明和重载由 Kernel API 查询 Skill 提供，按算子族的长篇范式由 Wiki 优化专题维护，不复制进卡片。精度判据按适用条件和来源版本写进 verification 卡。
4. **可以落地**：有能照着做的步骤、代码或命令，并且写明在哪个平台、哪个 CANN 版本上成立。只在一处观测到的结论要标明证据强度。
5. **不重复**：同一主题在多张上游文档里出现时合并成一张卡，保留全部来源。与已有卡片重叠的，补充到已有卡片里。

`apis` 参考卡、`operators` 源码案例、带内部编号或私有路径的过程记录，以及来源里找不到依据的泛化结论，都不收。

## 工程标准

| 方面 | 标准 |
| --- | --- |
| 格式 | 文件头九个字段、正文四节、篇幅和各节最少字数，见 [card-format.md](card-format.md)。随包卡片的 `status` 一律是 `stable` |
| 头部信息 | 要能指导检索：`title` 写问题和结论，`summary` 写现象、原因和处理，`use_when` 写真实的触发信号，`platforms` 写适用范围，`exec_model`、`scope`、`tags` 按词表标注。查询脚本靠这些字段排序和过滤；子分类索引只显示每张卡的标题、平台和触发信号，agent 顺着索引找卡片时看的就是这三项 |
| 内容 | 数字、API 名、错误码、日志原文照抄来源；来源之间结论相反时，把两边的成立条件都写进去；实测与推断分开说明 |
| 来源 | 每张卡的 `sources` 固定到 `sources.json` 记录的上游提交，或者是一个官方文档的 `https://` 地址。来源文件名要在 `来源与关联` 里出现 |
| 干净 | 不出现开发过程的痕迹（内部编号、证据等级、待办、路线档位）和本机路径，`validate.py` 会拦截其中的大部分 |
| 许可 | 上游以 CANN Open Software License Agreement Version 2.0 发布，本目录附带一份 [LICENSE](../LICENSE)。上游文件带有版权声明时，在 `来源与关联` 里保留这条声明 |

## 入库与刷新流程

```bash
python3 .asc_harness/modules/wikis/scripts/validate.py --root .asc_harness/modules/wikis/cards
python3 .asc_harness/modules/wikis/scripts/build_index.py --root .asc_harness/modules/wikis/cards --write
python3 .asc_harness/modules/wikis/scripts/build_index.py --root .asc_harness/modules/wikis/cards --check
```

三条都通过后，把卡片和重新生成的 `index.md`、`catalog.json` 一起提交。`build_index.py --write` 在写入前会做完整校验，卡片有问题时不写索引。

跟进上游更新时：

1. 在同时含有新旧两个提交的 cannbot-knowledge 检出上运行对比脚本。它列出每张卡片有哪些来源被修改、删除或改名，以及上游新增但没有卡片引用的文件：

   ```bash
   python3 .asc_harness/modules/wikis/scripts/audit_sources.py --checkout <检出> --to <新提交>
   ```

   省略 `--from` 时从 `sources.json` 记录的提交开始比较。脚本只读取检出，不执行其中的任何内容。浅克隆只含一个提交，比较要另备一份同时含有新旧提交的检出。

2. 逐张核对受影响的卡片，决定它是跟着改、保持不变还是删除。上游删除的文件不影响旧提交上的来源继续有效。
3. 上游新增的文档按上面的精选条件判断，合适的改写成新卡。
4. 更新 `sources.json` 里的提交号，重新运行校验和索引。

随包内容只在开发时更新，不在用户机器上同步上游，也不访问网络。

## 用户级 wikis

可通过环境变量 `ASC_USER_WIKIS_ROOT` 指定个人知识卡目录，目录结构和格式与随包相同，不进入本仓库。写入流程见查询 Skill 里的 [卡片约定](../../skills/query/asc-harness-query-find-wikis/references/card-conventions.md)。

用户卡片的来源可以写 `manual:<标识>`、`session:<标识>`、`evaluate:<标识>` 或一个 `https://` 地址。一张用户卡片要进入随包内容时，先按 cannbot-knowledge 的贡献流程提交到上游，取得固定的提交和路径后，再按本文的标准精选进来。上游不收的内容（例如只在本机环境成立的结论）留在用户级。
