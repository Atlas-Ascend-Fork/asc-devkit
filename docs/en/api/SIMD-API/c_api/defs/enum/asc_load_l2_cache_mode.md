# asc_load_l2_cache_mode

<!-- md-trans-meta sourceCommit=3b78762bab82ce009434e52e4196ad27dc29b8fe translatedAt=2026-12-28T14:59:20.344Z pushedAt=2026-12-29T08:12:46.116Z nl=2 -->

asc_load_l2_cache_mode indicates the L2 Cache management policy when data is moved from GM to the Unified Buffer (UB) or L1 Buffer. It can be used for:

- Vector data movement APIs, such as [asc_copy_gm2ub_align](../../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) and [asc_ndim_copy_gm2ub](../../vector_datamove/asc_ndim_copy_gm2ub.md).
- Matrix load APIs that support L2 Cache configuration, such as [asc_copy_gm2l1_align](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md), [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_2d_arch_3510.md), [asc_copy_gm2l1_nd2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md), and [asc_copy_gm2l1_dn2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) on the NPU architecture 3510.
- Load policy configuration and query on the scalar memory access path, such as [asc_set_scalar_cache_mode](../../cache_ctrl/asc_set_scalar_cache_mode.md) and [asc_get_scalar_load_cache_mode](../../cache_ctrl/asc_get_scalar_load_cache_mode.md).

For the impact of the L2 Cache management policy, see [L2 Cache Mode Best Practices](../../../../../../../examples/02_simd_c_api/02_features/00_data_movement/00_set_l2_cache_mode/README.md).

The header file path is: `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_load_l2_cache_mode : uint8_t {
    NORMAL_FIRST_VICTIM = 0,
    NORMAL_LAST_VICTIM = 1,
    NORMAL_PERSISTENT = 2,
    NOTALLOC_KEEP = 4,
    NOTALLOC_CLEAN = 5,
    NOTALLOC_DROP = 6
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | L2 Cache Management Policy |
|------|-----------|
| NORMAL_FIRST_VICTIM | Enables the L2 Cache and marks the allocated Cache Line with high replacement priority (FIRST_VICTIM), meaning it is evicted first when replacement occurs. |
| NORMAL_LAST_VICTIM | Enables the L2 Cache and marks the allocated Cache Line with low replacement priority (LAST_VICTIM), meaning it is retained first when replacement occurs. |
| NORMAL_PERSISTENT | Enables the L2 Cache. Data stored in the L2 Cache may be replaced. If you need to ensure specific data always remains in the L2 Cache, you can use resident mode.<br>Note that a Cache Line marked as resident can only be replaced by other Cache Lines also marked as resident. |
| NOTALLOC_KEEP | Does not enable the L2 Cache. Each read is directly from GM, and the state of existing Cache Lines remains unchanged. |
| NOTALLOC_CLEAN | Does not enable the L2 Cache. If an existing cache entry with the same address is present in the L2 Cache, it is retained and marked as Clean. A Cache Line marked as Clean is directly discarded when removed from the L2 Cache. |
| NOTALLOC_DROP | Does not enable the L2 Cache. If an existing cache entry with the same address is present in the L2 Cache, it is directly discarded. |

<!-- npu="950" id1 -->
> [!CAUTION] Caution
> For Ascend 950PR&950DT products, `NORMAL_PERSISTENT` is not supported yet.
<!-- end id1 -->

Clean and Dirty indicate whether a Cache Line needs to be written back to GM:

- Clean: The Cache Line is not marked as needing to be written back. It can be directly discarded when replaced, without writing back to GM.
- Dirty: The Cache Line contains modified data that has not yet been written back to GM. When replaced, the modified data must first be written back to GM.
