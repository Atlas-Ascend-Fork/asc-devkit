# Ascend C API 4 级头文件注释索引（使用指南）

本目录提供基于仓内 `include/c_api/**/*.h` Doxygen 注释的 **4 级头文件索引构建与查询能力**（纯 Python 3.10+ 标准库 SQLite + FTS5，跨 Linux / macOS / Windows / WSL 零第三方依赖）。

## 目录组成

| 路径 | 职责 |
| --- | --- |
| [skills.json](skills.json) | 允许读取的 `asc-devkit` 文件白名单（C API / SIMT / Basic API 头文件、文档与示例） |
| [access.py](access.py) | 统一命令行入口（建索引、检查新鲜度、读常驻规则、浏览目录、组合检索、精确查重载与有界读文件） |
| [comments/rule.md](comments/rule.md) | 常驻全局不变量与分组规则（VF 恒属 `PIPE_V`、`PAT_*` / `MEM_TYPE` 常量、地址空间强转等） |
| [comments/schema.json](comments/schema.json) | 3 支柱 × 16 类纯执行域 Profile 与 L0/L2 注释字段定义 |
| [comments/sources/dav-3510/group_contracts.json](comments/sources/dav-3510/group_contracts.json) | `dav-3510` 28 个 `@ingroup` 分组常驻契约 |
| [comments/scripts/header_index.py](comments/scripts/header_index.py) | 4 级 SQLite/FTS5 索引构建与检索核心 |
| [comments/scripts/comment_schema.py](comments/scripts/comment_schema.py) | C API 头文件声明与 Doxygen 元数据只读解析器 |

配套原子型查询 Skill 位于 [asc-harness-query-find-kernel-apis](../skills/query/asc-harness-query-find-kernel-apis/SKILL.md)。

## 快速开始

在仓库根目录或已初始化工作区中统一使用 `.asc_harness/modules/apis`（工作区调用 Skill 脚本时将路径替换为 `.agents/skills/asc-harness-query-find-kernel-apis/scripts/api_query.py`；默认索引 `include/c_api/`，产物缓存至用户目录 `~/.cache/asc_harness/api-index/<arch>-<hash>/`，可通过 `ASC_API_INDEX_DIR` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖，不向仓内写入临时文件）：

### 1. 构建 / 增量刷新索引

```sh
# 首次全量构建（约 2–3 秒）；后续按头文件 SHA-256 增量刷新（无变更约 30 ms）
python3 .asc_harness/modules/apis/comments/scripts/header_index.py build

# 检查索引是否与当前头文件一致
python3 .asc_harness/modules/apis/comments/scripts/header_index.py status
```

也可通过统一入口执行等价命令：`python3 .asc_harness/modules/apis/access.py index-build` / `index-status`。

### 2. 使用索引查询 C API

```sh
# 1) 读取常驻全局不变量或指定 Profile 分组契约
python3 .asc_harness/modules/apis/access.py rules
python3 .asc_harness/modules/apis/access.py rules --profile vf_ub_mem

# 2) 按 3 支柱 x 16 类执行域浏览目录
python3 .asc_harness/modules/apis/access.py catalog --domain VF --format text

# 3) 关键词 / 子词 + L2 结构化字段联合检索
python3 .asc_harness/modules/apis/access.py search "subnormal exp" --dtype float --format text --limit 5
python3 .asc_harness/modules/apis/access.py search --vf-pipeline VEC_LOAD --paired-api asc_loadunalign_pre --format text

# 4) 精确查符号族或 override_id 并直出头文件完整注释与声明切片
python3 .asc_harness/modules/apis/access.py lookup asc_fma --read
python3 .asc_harness/modules/apis/access.py lookup asc_exp__vf32_vb --read

# 5) 按白名单有界读取任意允许的头文件或文档切片
python3 .asc_harness/modules/apis/access.py discover
python3 .asc_harness/modules/apis/access.py read include/c_api/reg_compute/compute/reg_fused.h --offset 844 --limit 40
```

### 3. 通过只读查询 Skill 调用（同时支持 C API 与 SIMT）

```sh
# C API（读取预构建 4 级索引）
python3 .asc_harness/modules/skills/query/asc-harness-query-find-kernel-apis/scripts/api_query.py search "subnormal exp" --dtype float --limit 5
python3 .asc_harness/modules/skills/query/asc-harness-query-find-kernel-apis/scripts/api_query.py lookup asc_fma --read

# SIMT（只读实时扫描原生 include/simt_api/**/*.h，不依赖 C API 索引）
python3 .asc_harness/modules/skills/query/asc-harness-query-find-kernel-apis/scripts/api_query.py catalog --scope simt
python3 .asc_harness/modules/skills/query/asc-harness-query-find-kernel-apis/scripts/api_query.py lookup asc_shfl_xor --scope simt --dtype float --read --format text
```
