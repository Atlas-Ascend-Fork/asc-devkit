# asc_store_l2_cache_mode

<!-- md-trans-meta sourceCommit=3b78762bab82ce009434e52e4196ad27dc29b8fe translatedAt=2026-12-28T14:59:42.635Z pushedAt=2026-12-29T08:12:46.117Z nl=2 -->

asc_store_l2_cache_mode indicates the L2 Cache policy used when data is moved from the Unified Buffer (UB) or L0C Buffer to GM. It can be used for:

- Vector data movement APIs, for example, [asc_copy_ub2gm_align](../../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md).
- Matrix move-out APIs that support L2 Cache configuration, for example, [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md) on NPU architecture 3510.
- Store policy configuration and query on the scalar memory access path, for example, [asc_set_scalar_cache_mode](../../cache_ctrl/asc_set_scalar_cache_mode.md) and [asc_get_scalar_store_cache_mode](../../cache_ctrl/asc_get_scalar_store_cache_mode.md).

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Class Definition

```cpp
enum class asc_store_l2_cache_mode : uint8_t {
    NORMAL_FIRST_VICTIM = 0,
    NORMAL_LAST_VICTIM = 1,
    NORMAL_PERSISTENT = 2,
    NOTALLOC_CLEAN = 4,
    WT_SHARE_FIRST_VICTIM = 12
};
```

## Detailed Description of Enum Values

**Table 1** Description of enum values

| Enum Value | L2 Cache Policy |
| ------ | ----------- |
| NORMAL_FIRST_VICTIM | Enables the L2 Cache and marks the allocated Cache Line as high replacement priority (FIRST_VICTIM), meaning it is evicted first when replaced. |
| NORMAL_LAST_VICTIM | Enables the L2 Cache and marks the allocated Cache Line as low replacement priority (LAST_VICTIM), meaning it is retained first when replaced. |
| NORMAL_PERSISTENT | Enables the L2 Cache. Data stored in the L2 Cache may be replaced. If you need to ensure specific data always remains in the L2 Cache, you can use resident mode.<br>A Cache Line marked as resident can only be replaced by other Cache Lines also marked as resident. |
| NOTALLOC_CLEAN | Does not enable the L2 Cache. If an existing cache entry with the same address is present in the L2 Cache, it is retained and marked as Clean. A Cache Line marked as Clean is directly discarded when removed from the L2 Cache. |
| WT_SHARE_FIRST_VICTIM | Enables the L2 Cache, adopts the write-through policy, and marks the newly allocated Cache Line as high replacement priority (FIRST_VICTIM), meaning it is evicted first when replaced.<br>write-through means that when data is written, GM and the L2 Cache are updated synchronously. The Cache Line does not need to be marked as Dirty, and there is no need to wait for the Cache Line to be replaced or for a Clean operation to be performed before writing back to GM.<br>share means that the Cache Line allocated in this mode is in the Shared state. In the MESI cache coherence protocol, Shared indicates that the Cache Line is in the Clean state, its data is consistent with the next-level storage, and other caches are allowed to hold valid copies of the same address. |

<!-- npu="950" id1 -->
> [!CAUTION] Caution
> For Ascend 950PR&950DT products, the `NORMAL_PERSISTENT` feature is not supported yet.
<!-- end id1 -->

Clean and Dirty indicate whether a Cache Line needs to write back to GM:

- Clean: The Cache Line is not marked as needing to write back. It can be discarded directly when replaced, with no need to write back to GM.
- Dirty: The Cache Line contains modified data that has not yet been written back to GM. When replaced, the modified data needs to be written back to GM first.

A Clean operation writes the modified data in a Dirty Cache Line back to GM and marks it as Clean.
