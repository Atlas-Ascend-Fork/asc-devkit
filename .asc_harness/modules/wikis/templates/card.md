---
title: 一句话说清现象和结论，8 到 70 个字符
summary: 什么现象，原因是什么，怎么处理。两三句，50 到 240 个字符，会出现在索引页和检索结果里。
use_when:
  - 读者当时能看到的信号：报错原文、日志行、命令输出或代码写法
  - 第二条触发信号，换一个角度，不要复述标题和摘要
platforms: [950]
exec_model: [simd]
scope: [kernel]
tags: [domain/data-movement, symptom/device-error, mechanism/dma-alignment, technique/probe, tool/plog, error/507035]
status: stable
sources:
  - cannbot-knowledge@c3d47762cd9482933faf6f1787569cc8cd8891c2:ops/ascendc/runbooks/<相对于 knowledge/ 的路径>.md
---

# 与 title 一致

## 适用条件

- 什么情况下适用，在哪个平台和 CANN 版本上验证过。
- 明确不覆盖什么。

## 要点

**先给判别方法。** 读者要做的第一个判断，以及依据的信号。

```bash
必要时放最短的命令或代码。
```

**再给处理办法。** 结论在前，证据在后。数字、API 名和日志原文照抄来源。

## 验证与边界

- 哪些结论是实测，哪些是推断。
- 反例、失效条件，换版本后要先确认什么。

## 来源与关联

- 来源：example_source.md（`ops/ascendc/runbooks/xxx/`），一句话说明它支持了哪部分结论。
- 相关问题见 `[另一张卡的标题](../其他子分类/other-card.md)`。
