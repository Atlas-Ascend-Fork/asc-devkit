---
name: asc-harness-tools-verify-precision
description: 原子工具技能：执行通用张量误差形态统计、多维精度批检（浮点/逐位/整数/混合量化/随机分布）、边界输入构造与可重放测试套件预算校验。不内置容差默认值，不调用其他 Skill。
---

# 通用精度校验与误差分析工具（`tools-verify-precision`）

本 Skill 是 `ToolUse` 层原子校验与统计工具集，负责对实测输出张量与独立 Golden 执行确定性数值比对、误差形态定位、边界输入生成与用例套件预算校验。**所有精度工具均不内置默认容差**，容差标准必须由调用方显式传入。

## 内置脚本清单

| 脚本 | 核心能力 | 典型用途 |
| --- | --- | --- |
| `scripts/error_analysis.py` | 计算逐位置 `max_abs` / `max_rel` / `first_bad_index` / NaN-Inf 统计与误差形态摘要 | 精度调试 Step 1 误差形态定位 |
| `scripts/gen_boundary_test.py` | 构造零值、极值、subnormal、NaN/Inf 与非对齐尾块边界张量 | 最小复现与边界覆盖 |
| `scripts/suite_tool.py` | 规划用例预算、校验可重放测试清单结构与去重合法性 | 泛化测试套件构造与校验 |
| `scripts/batch_precision_check.py` | 按外部显式容差逐 case 批量校核浮点输出 | 浮点算子批量验收 |
| `scripts/bitwise_match.py` | 对纯搬移、重排与索引类输出执行严格逐位一致比对 | 零误差搬移算子验收 |
| `scripts/integer_compute_check.py` | 对整数运算结果执行精确值与溢出边界校核 | 整数算子验收 |
| `scripts/mixed_tolerance_check.py` | 对量化与多输出算子按通道分别应用独立容差判据 | 量化/混合输出验收 |
| `scripts/random_distribution_check.py` | 对随机算子输出执行统计分布与矩检验 | 随机算子验收 |

## 使用约定

从工作区根目录直接调用（无需 `cd` 进入 Skill 符号链接目录）；涉及 `numpy` 的脚本（如 `error_analysis.py` / `gen_boundary_test.py`）须使用已安装 `numpy` 的 Python 3.10+ 解释器（例如目标执行环境的 venv Python）：

```bash
# 误差形态分析（支持具名参数与位置参数，外部显式给定容差）
python3 .agents/skills/asc-harness-tools-verify-precision/scripts/error_analysis.py \
  --actual out.npy --golden ref.npy --rtol 1e-4 --atol 1e-5

# 测试套件清单校验与自测（纯标准库，无需 numpy）
python3 -m unittest discover -s .agents/skills/asc-harness-tools-verify-precision/scripts -p 'test_*.py' -v
```

- 每个校验脚本均兼容 Python 3.10+；缺失容差参数时仅输出客观误差指标或拒绝给出 `pass` 判定。

## 交接契约

- 输入字段 实测张量（NPU 输出数据）、参考张量（独立 Golden 数据）、校验判据（调用方显式容差或用例清单）
- 输出字段 误差统计（最大绝对与相对误差及首个越界位置）、逐例判定（pass 或 fail 及原因）、套件校验结果（覆盖与合法性摘要）
- 公共契约来源 任务指定的精度校验规范与各脚本 CLI 参数定义
- 契约版本 随来源（调用方精度标准修订号）

## 独立验收

- 输入 成对的实测与参考张量及显式容差标准，或待校验的用例清单。
- 交付 机读的误差形态统计、逐 case 判定结论或合法性校验报告。
- 缺项 缺少参考输出或容差判据时显式标注未判定并仅返回客观统计，不编造默认阈值。
- 边界 仅执行离线张量统计与校验，不调用其他 Skill、不检索知识库、不修改算子源码。
