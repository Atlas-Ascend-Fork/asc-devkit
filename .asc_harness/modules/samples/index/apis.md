# API 索引（按能力域分组）

用于从关键硬件 API/编程特性反查样例（仅列具区分度的接口；核函数/VF/Tiling 入口行号见各样例 `outline.json`）。

## 量化与低比特类型转换

- `asc_bfloat162float`: engram_gate
- `asc_float2bfloat16_rn`: engram_gate

## 同步、缓存一致性与原子操作（Sync / DCCI / Atomic）

- `asc_mem_bar`: engram_gate
- `asc_sync_notify`: engram_gate
- `asc_sync_pipe`: engram_gate
- `asc_sync_wait`: engram_gate

## 向量搬运、规约、掩码与数学（MTE / Vector）

- `asc_abs`: engram_gate
- `asc_add`: engram_gate
- `asc_add_scalar`: engram_gate
- `asc_copy_gm2ub_align`: engram_gate
- `asc_copy_ub2gm_align`: engram_gate
- `asc_copy_ub2ub`: engram_gate
- `asc_create_mask_b32`: engram_gate
- `asc_div`: engram_gate
- `asc_duplicate`: engram_gate
- `asc_duplicate_scalar`: engram_gate
- `asc_exp`: engram_gate
- `asc_init`: engram_gate
- `asc_loadalign`: engram_gate
- `asc_loadalign_unpack`: engram_gate
- `asc_lt_scalar`: engram_gate
- `asc_max_scalar`: engram_gate
- `asc_mul`: engram_gate
- `asc_mul_scalar`: engram_gate
- `asc_reduce_sum`: engram_gate
- `asc_select`: engram_gate
- `asc_sqrt`: engram_gate
- `asc_storealign`: engram_gate
- `asc_storealign_pack`: engram_gate
- `asc_update_mask_b32`: engram_gate

## SIMT、VF 与多卡通信（非 `asc_*` 关键特性）

- `__simd_vf__ (direct call)`: engram_gate
