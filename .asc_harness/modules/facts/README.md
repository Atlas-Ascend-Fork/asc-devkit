# 结构化事实 facts

本目录保存只读结构化事实，按独立 fact pack 组织，位于仓内 `.asc_harness/modules/facts/`：

| 目录 | 内容 |
| --- | --- |
| [`hardware/`](hardware/README.md) | 昇腾 NPU 硬件事实模型：SQLite/CSV 数据、schema、查询脚本与建模文档 |

配套原子型查询 Skill 位于 [asc-harness-query-find-hardware-facts](../skills/query/asc-harness-query-find-hardware-facts/SKILL.md)。

非结构化的任务型知识放在 [`modules/wikis/`](../wikis/README.md)，不在此目录维护。
