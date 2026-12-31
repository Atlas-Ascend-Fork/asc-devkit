# C API 4 级头文件注释索引查询指南

本指南面向 `scripts/api_query.py`（Skill 查询入口）与 `access.py`（工作区与 `asc-devkit` 源码仓统一使用 `.asc_harness/modules/apis/access.py`）。4 级头文件注释索引默认缓存至用户目录 `~/.cache/asc_harness/api-index/`，首次查询时按需自动构建并在上游头文件或本地注释变更时按文件哈希自动增量刷新，始终不修改上游 SDK 源码。

## 1. 命令速查

以下命令在 Skill 目录下使用 `python3 scripts/api_query.py`（在已初始化工作区根目录调用时替换为 `.agents/skills/asc-harness-query-find-kernel-apis/scripts/api_query.py`，在 `asc-devkit` 源码仓根目录为 `.asc_harness/modules/skills/query/asc-harness-query-find-kernel-apis/scripts/api_query.py`）；也可直接运行 `python3 .asc_harness/modules/apis/access.py <子命令>`。

| 目的 | 命令 |
| --- | --- |
| 检查索引与原生 SIMT 头文件状态 | `status [--scope c_api\|simt\|all] [--format text\|json]` |
| 读取常驻全局不变量与分组契约 | `rules [--section all\|invariants\|profiles\|schema\|index] [--profile PROFILE_ID] [--max-chars 8000] [--format text\|json]` |
| 查看 C API 16 类目录或 SIMT 头文件目录 | `catalog [--scope c_api\|simt\|all] [--profile ID] [--domain VF\|AIV\|AIC\|Scalar\|Core] [--header SUB] [--max-chars 8000] [--format text\|json]` |
| 关键词/子词 + 结构化字段联合检索 | `search [QUERY] [--scope c_api\|simt\|all] [--api PAT] [--profile ID] [--domain DOM] [--dtype T] [--pipeline P] [--vf-pipeline VP] [--num-mode SUB] [--paired-api SUB] [--call-scope SUB] [--header SUB] [--arity N] [--limit N] [--max-chars 8000] [--format text\|json]` |
| 两段式查符号族或单次多符号 / 批量 `override_id` 精读切片 | `lookup [api_name_or_id ...] [--override-id ID ...] [--scope c_api\|simt\|all] [--dtype T] [--arity N] [--header SUB] [--read] [--max-chars 8000] [--format text\|json]` |
| 读取白名单内 SDK 文件指定行区间 | `read <仓内相对路径> --offset N --limit M [--max-chars 8000] [--format json\|text]` |
| 查看允许读取的 SDK 白名单目录 | `discover [--max-chars 8000] [--format json\|text]` |

> **统一 `--format json` 契约与参数提示**：
> - 管道接 `json.load` / `jq` 时请显式传入 `--format json`。所有子命令的 JSON 输出顶层均固定包含 `ok`、`command`、`count`、`items`（数组），并同步保留 `hits` / `overloads` / `hit` 旧字段向后兼容；错误时同样向 `stdout` 输出合法 JSON（`ok: false` + `error`）并返回非 0 退出码。
> - `--profile` 仅接受下表 16 类功能 Profile ID（目标架构请用 `--arch`，默认 `dav-3510`；执行域请用 `--domain`）。

### 常用检索组合示例

```sh
# 1. 先查全局不变量与分组契约（VF 恒为 PIPE_V、PAT_* 枚举、MEM_TYPE 常量、地址空间强转）
python3 scripts/api_query.py rules --section invariants
python3 scripts/api_query.py rules --profile vf_ub_mem

# 2. 按功能域或头文件浏览目录
python3 scripts/api_query.py catalog --domain VF --format text
python3 scripts/api_query.py catalog --header reg_reduce.h --format json

# 3. 语义 + 结构化联合检索
python3 scripts/api_query.py search "subnormal exp" --dtype float --limit 5
python3 scripts/api_query.py search "float2bfloat16" --limit 5
python3 scripts/api_query.py search --vf-pipeline VEC_LOAD --paired-api asc_loadunalign_pre
python3 scripts/api_query.py search --profile cube_dma --pipeline PIPE_MTE2 --paired-api asc_set_gm2l1_nz_para
python3 scripts/api_query.py search --num-mode FLOAT --profile arith_basic

# 4. 两段式查重载与单次多符号 / 批量精读声明切片（默认 --format text 与 --max-chars 8000；>3 重载自动输出共享契约 + override_id 签名表）
python3 scripts/api_query.py lookup asc_copy_ub2gm_align --read
python3 scripts/api_query.py lookup asc_add asc_mul asc_fma --dtype fp32 --read
python3 scripts/api_query.py lookup asc_copy_ub2gm_align --dtype fp16 --read
python3 scripts/api_query.py lookup --override-id asc_exp__vf32_vb --override-id asc_fma__vf32_vf32_vf32_vb --read

# 5. 轻量只读检索原生 SIMT 头文件（不依赖 C API 索引，自动提取原型、行号与随附注释）
python3 scripts/api_query.py catalog --scope simt
python3 scripts/api_query.py search "warp shfl" --scope simt --limit 5
python3 scripts/api_query.py lookup asc_shfl_xor --scope simt --read

# 6. 按索引返回的 offset / limit 直读目标切片，或按白名单读 SIMT / 示例
python3 scripts/api_query.py read include/c_api/reg_compute/compute/reg_fused.h --offset 844 --limit 40
python3 scripts/api_query.py read include/simt_api/asc_simt.h --offset 0 --limit 80
```

## 2. 3 支柱 × 16 类纯执行域 Profile 路由表

| 支柱 | Profile ID | 执行域 | 典型接口与核心 L2 字段 |
| --- | --- | --- | --- |
| 计算与变换 | `arith_basic` | `VF` | `asc_exp`/`asc_add`/`asc_div`；`@max_ulp`、`@boundary`、`@num_mode`、`@alt_impl` |
| 计算与变换 | `fused_reduce` | `VF` | `asc_fma`/`asc_reduce_sum`/`asc_reduce_max`；`@max_ulp`、`@math_model`、`@boundary`、`@num_mode` |
| 计算与变换 | `reg_convert` | `VF` | `asc_half2float`/`asc_float2bfloat16_rn`；`@rounding`、`@boundary`、`@num_mode` |
| 计算与变换 | `reg_compare` | `VF` | `asc_eq`/`asc_gt`/`asc_lt`；`@boundary` |
| 计算与变换 | `reg_move_logic` | `VF` | `asc_create_mask_*`/`asc_update_mask_*`/`asc_select`/`asc_or`/`asc_gather`；L0 `@param`/`@return` |
| 计算与变换 | `scalar_convert` | `Scalar` | `asc_float2half_ro`（标量）；`@pipeline`、`@rounding`、`@boundary`、`@num_mode` |
| 计算与变换 | `scalar_bit` | `Scalar` | `asc_clz`/`asc_ffs`；`@pipeline` |
| 计算与变换 | `ub_sort_transpose` | `AIV` | `asc_mrgsort4`/`asc_transto5hd_b16`；`@pipeline`、`@alignment`、`@overlap`、`@paired_api` |
| 计算与变换 | `cube_compute` | `AIC` | `asc_mmad`/`asc_mmad_mx`；`@pipeline`、`@math_model`、`@layout`、`@boundary`、`@num_mode`、`@paired_api` |
| 数据搬运与缓存 | `vf_ub_mem` | `VF` | `asc_loadalign`/`asc_storealign`/`asc_loadunalign`；`@vf_pipeline`、`@alignment`、`@paired_api` |
| 数据搬运与缓存 | `vector_dma` | `AIV` | `asc_copy_gm2ub*`/`asc_copy_ub2ub`/`asc_ndim_copy_gm2ub`；`@pipeline`、`@alignment`、`@overlap`、`@paired_api` |
| 数据搬运与缓存 | `scalar_mem_atomic` | `Scalar` | `asc_load_dev`/`asc_store_dev`/`asc_atomic_*`/`asc_dcci_*`；`@pipeline`、`@alignment`、`@paired_api` |
| 数据搬运与缓存 | `cube_dma` | `AIC` | `asc_copy_gm2l1_nd2nz`/`asc_copy_l12l0a*`/`asc_copy_l0c2gm`；`@pipeline`、`@alignment`、`@layout`、`@sync`、`@overlap`、`@paired_api` |
| 同步与配置 | `core_sync` | `Core` | `asc_sync_notify`/`asc_sync_wait`/`asc_sync_block_wait`；`@pipeline`、`@sync`、`@call_scope` |
| 同步与配置 | `sys_config` | `Core` | `asc_set_saturation_flag`/`asc_set_atomic_*`/`asc_set_va_reg`/`asc_set_ctrl`；`@pipeline`、`@call_scope`、`@paired_api` |
| 同步与配置 | `vf_sync` | `VF` | `asc_mem_bar`；`@vf_pipeline`、`@sync` |

## 3. 索引缓存与重建

- 默认索引缓存位于 `~/.cache/asc_harness/api-index/<arch>-<hash>/`（可通过 `ASC_API_INDEX_DIR` 或 `ASC_HARNESS_CACHE_DIR` / `ASC_DEVKIT_CACHE_DIR` 覆盖），首次查询自动构建，上游 `asc-devkit` 或本地注释变更时自动按文件哈希增量刷新。
- 如需显式检查或全量重建索引，可直接运行（工作区与源码仓统一路径）：
  - 检查状态：`python3 .asc_harness/modules/apis/comments/scripts/header_index.py status --arch dav-3510`
  - 强制全量重建：`python3 .asc_harness/modules/apis/comments/scripts/header_index.py build --arch dav-3510 --force`
- 离线排查或使用独立检出时，可显式传入 `--index-dir <DIR>` 和 `--root <asc-devkit>`（或设置 `ASC_DEVKIT_ROOT`）。
