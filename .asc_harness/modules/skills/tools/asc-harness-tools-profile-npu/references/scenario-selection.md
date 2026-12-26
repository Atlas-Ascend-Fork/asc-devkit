# 应用计时、单算子归因与正确性检查

按本次要回答的问题选择入口。正式任务已指定计时器或验收协议时，沿用该协议。

| 场景 | 执行入口 | 读取的证据 |
| --- | --- | --- |
| 应用计时、基线与候选对照 | 采集技能的 `scripts/collect_perf_application.py` 调用 `msprof --application`。本仓标准协议每例运行 10 组相邻 warmup 和 target。 | 对每个 target 汇总其 kernel 序列耗时，再取中位数。若目标是端到端时延，按任务协议单独测量完整调用。 |
| 多 rank 通信与计算重叠 | 按采集技能的 [MC² 多 rank 指南](mc2-collection-details.md) 使用应用级 `msprof`。 | 对齐各 rank 的计算、通信和等待，定位限制整体完成时间的任务。 |
| 单算子归因，需要筛选一次启动或已有 OPPROF | 按[单算子采集指南](msprof-op-guide.md) 使用 `msprof op` 或直接调用 `msopprof`。 | 匹配 kernel、输入和启动序号，分析计算、访存及流水指标。 |
| 单算子归因，需要逐 block 指标、采样流水或已有 .npu-rep | 按 asc-tools 的 `skills/tool-npu-compute/SKILL.md` 核对 SoC 和调用方式，选择 `npu-compute` 的 Section，或用 `--import` 读取已有报告。 | 按 block 比较 PipeUtilization、Memory，按需查看 Pipeline。 |
| 运行正确性，疑似越界、同步、未初始化或竞争 | 直接调用可用的 `npu-check`，按症状选择 memcheck、synccheck、initcheck 或 racecheck。 | 核对实际检测范围、诊断日志、错误摘要及检查完成状态。 |
| 数值正确性，输出是否符合算子定义 | 直接运行任务提供的 Golden 或 checker。 | 对同一输入按任务规定的 dtype、容差和误差指标逐例验证。 |
