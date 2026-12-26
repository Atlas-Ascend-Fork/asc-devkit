# Ascend C SDK 接口证据与头文件边界约定

本文件定义 `modules/apis/`（契约版本 `apis.v1`）作为唯一 SDK 接口真源的取证规则：

1. **优先走 4 级本地 FTS5 索引**：通过 `header_index.py`（`catalog` / `search` / `lookup` / `rules`）按 `arch`、`domain`、`dtype`、`pipeline` 与 `arity` 精准定位，再按返回文件路径与行号定点核验头文件原文。
2. **SIMT 接口直扫头文件**：涉及 `__simt_vf__`、warp/block 同步或 SIMT 原子原语时，直接通过 `access.py` 只读扫描 `include/simt_api/` 或目标 SDK 头文件并记录路径与符号签名。
3. **只读缓存不污染仓内**：4 级索引默认构建在 `$ASC_HARNESS_CACHE_DIR/api-index/`（兼容 `$ASC_DEVKIT_CACHE_DIR/api-index/`），查询脚本只读打开，绝不向 `asc-devkit` Git 工作树写入临时索引文件。
4. **证据字段要求**：凡采纳接口签名、流水归属或数值模式结论，必须附带头文件路径、符号名与目标架构标识（如 `dav-3510`）。
