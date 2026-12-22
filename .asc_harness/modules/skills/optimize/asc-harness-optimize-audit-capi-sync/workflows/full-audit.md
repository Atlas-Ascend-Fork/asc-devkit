# 全量审计

1. 核对源码快照、角色、场景和入口。把 `.asc`、设备头文件及对端实际代码列入请求。
2. 运行 `scan --check all`。核对 `files`、`coverage`、`gaps` 和 `events`，记录未解析封装。
3. 从 `dependencies` 展开 producer 和 consumer，核对中间同步方向、字节范围和循环槽位。按 `cases` 查询同规则变异样例。
4. 为每个候选保留行号、置信度、修改方案和验证方法。报告与实验一起保存。
