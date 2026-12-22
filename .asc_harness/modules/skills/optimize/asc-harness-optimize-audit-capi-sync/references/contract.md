# 调用契约

`scan` 接受显式源文件、目录，或 `--request request.json`。目录递归收集 `.asc/.c/.cc/.cpp/.cxx/.h/.hpp/.ii`。清单路径相对请求文件目录，适合一个实验中的多个不同入口。预处理输入的行号对应实际提交的文件。保留其与原文件的映射供复核。

```json
{"schema_version":"1","candidate_id":"exp-18","scene_id":"mixed","target":"950DT","units":[{"file":"aic.asc","entry":"producer"},{"file":"aiv.asc","entry":"consumer"}]}
```

不传 `--out` 时 stdout 为完整 JSON。传目录时原子写 `report.json`，stdout 为摘要。每次尝试使用独立目录。报告含源码、分析器 SHA256、实际函数、事件、依赖、覆盖缺口、候选、决策和耗时。退出码 0 表示本次分析形成有效报告，2 表示输入失败，3 表示执行超时或资源错误。读取报告前检查本次进程状态、候选身份和摘要哈希。

`--budget-ms` 为按翻译单元检查的软预算；调度器需要严格墙钟上限时给子进程设置 timeout。仅在已校准的快照和平台配置上使用 `gate`。现场始终保留独立精度、功能和性能检查。

单位条目可提供实际 launch 的 `participant`，取 `AIC`、`AIV0` 或 `AIV1`。模式 4 会按方向和物理通道映射对端 ID。S6 可传 `--baseline 父实验/report.json`，摘要仅返回新增问题示例及增减数量，完整报告保留全部 finding 与父证据摘要。
