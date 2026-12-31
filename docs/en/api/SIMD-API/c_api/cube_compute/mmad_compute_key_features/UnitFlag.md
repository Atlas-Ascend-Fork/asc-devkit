# UnitFlag

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:42:46.840Z pushedAt=2026-12-29T08:12:46.082Z nl=2 -->

**Description:**

The core function of unitFlag is as follows: asc_mmad and the L0C Buffer eviction API introduce a unit-flag mechanism that implements fine-grained data synchronization at the granularity of memory blocks, thereby effectively reducing synchronization latency and improving overall system performance. When the UnitFlag switch is enabled, for memory blocks in the L0C Buffer, the hardware provides a unit flag indicating whether the block is readable or writable. The specific size of a memory block is controlled by the hardware behavior, and users do not need to be aware of it.

asc_mmad enables the unit flag through `asc_unit_flag_mode::ENABLE_KEEP` or `ENABLE_UPDATE`.

When `unit_flag_mode == asc_unit_flag_mode::ENABLE_KEEP`, the unitFlag function is enabled. After the hardware completes instruction execution, the unit flag is not changed;

- For write operations (the asc_mmad API), if the unit flag is 0, the hardware directly writes to the L0C Buffer; otherwise, if the unit flag is 1, the write operation waits until the unit flag becomes 0. After execution completes, the unit flag is maintained at 0;
- For read operations (the L0C Buffer eviction API), if the unit flag is 1, the hardware directly reads the L0C Buffer; otherwise, if the unit flag is 0, the read operation waits until the unit flag becomes 1. After execution completes, the unit flag is maintained at 1;

When `unit_flag_mode == asc_unit_flag_mode::ENABLE_UPDATE`, the unitFlag function is enabled. After the hardware completes instruction execution, the unit flag is changed;

- For write operations (the asc_mmad API), if the unit flag is 0, the hardware directly writes to the L0C Buffer; otherwise, if the unit flag is 1, the write operation waits until the unit flag becomes 0. After execution completes, the unit flag is set to 1;
- For read operations (the L0C Buffer eviction API), if the unit flag is 1, the hardware directly reads the L0C Buffer; otherwise, if the unit flag is 0, the read operation waits until the unit flag becomes 1. After execution completes, the unit flag is set to 0;

Based on the above features, if a user performs matrix multiplication where matrix A is \[128, 1024\] and matrix B is \[1024, 128\], and needs to iterate along the K axis, assuming each iteration has a K length of 128, then 8 iterations are required. In this case, 8 asc_mmad operations correspond to 1 eviction operation;

- The first 7 asc_mmad operations are all set to `asc_unit_flag_mode::ENABLE_KEEP`. After writing, the unit flag remains 0, ensuring that subsequent asc_mmad operations can write to the L0C Buffer;
- The last asc_mmad operation is set to `asc_unit_flag_mode::ENABLE_UPDATE`. After writing, the unit flag is set to 1, ensuring that Fixpipe can read the L0C Buffer;
- The eviction API is set to `asc_unit_flag_mode::ENABLE_UPDATE`. After reading, the unit flag is set to 0, ensuring that subsequent asc_mmad API calls can write data to the L0C Buffer successfully;

If a user needs to evict the result of a single asc_mmad operation in multiple evictions, for example, when the L0C Buffer of the asc_mmad computation result is M\(128\) x N\(256\) and is evicted in two evictions along the N axis, then one asc_mmad operation corresponds to two eviction operations;

- For asc_mmad, `asc_unit_flag_mode::ENABLE_UPDATE` needs to be set to ensure that the L0C Buffer data can be read during eviction;
- Each eviction API is set to `asc_unit_flag_mode::ENABLE_UPDATE`. After reading, the unit flag is set to 0, ensuring that subsequent other asc_mmad API calls can write data successfully when reusing this L0C Buffer address;

When unitFlag is enabled, asc_mmad and the L0C Buffer eviction API perform read and write operations on the same fractal L0C Buffer. Therefore, keeping the read/write order of asc_mmad computation and the L0C Buffer eviction API consistent helps achieve better performance.

When calling the asc_mmad API, configure the computation direction through [asc_set_mmad_direction_m](../mmad_compute_aux_config/asc_set_mmad_direction_m.md) or [asc_set_mmad_direction_n](../mmad_compute_aux_config/asc_set_mmad_direction_n.md). For specific descriptions of the computation direction and recommended scenarios, see the corresponding API documentation.

**Figure 1** asc_mmad and the L0C Buffer eviction API simultaneously write/read along the M direction

![asc_mmad and the L0C Buffer eviction API simultaneously write/read along the M direction](../../../../figures/mmad_unitflag.png "asc_mmad and the L0C Buffer eviction API simultaneously write/read along the M direction")

For the compute-side API, see [asc_mmad](../mmad_compute/asc_mmad.md). For the eviction-side API, see [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm.md) and [asc_copy_l0c2l1](../../cube_datamove/cube_compute_store/asc_copy_l0c2l1.md). For the mode definition, see [asc_unit_flag_mode](../../defs/enum/asc_unit_flag_mode.md). For state initialization and configuration override behavior, see [asc_set_l0c_copy_config](../../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md).

<!-- npu="950" id1 -->
For Ascend 950PR&950DT products, also see [asc_copy_l0c2ub](../../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md).
<!-- end id1 -->

**Constraints:**

- Both asc_mmad and the L0C Buffer eviction API provide a UnitFlag control parameter to control the enabling of this function. Ensure that both are enabled simultaneously for the function to take effect properly.
- When you want to control the same L0C Buffer memory space to be continuously operated only by multiple asc_mmad or multiple eviction instructions, set the unit_flag_mode of the first n-1 instructions to `asc_unit_flag_mode::ENABLE_KEEP` to maintain the continuous occupied state of the operated memory space, and set the last instruction to `asc_unit_flag_mode::ENABLE_UPDATE` to release the occupied state.
- When the unitFlag function is enabled, it is recommended that the amount of data computed by asc_mmad remain consistent with the amount of data evicted. If asc_mmad computes a large block of data (M × N = 128 × 128) but only a portion of it is evicted (M × N = 64 × 64), execution exceptions may occur. You can reset the L0C Buffer state through the `asc_set_l0c_copy_config` API.

**Example snippet for iteration loop along the K axis:**

```cpp
asc_set_mmad_direction_n();
// Call asc_mmad k_round times.
for (uint16_t i = 0; i < k_round; ++i) {
    // Set the first k_round-1 iterations to ENABLE_KEEP to ensure that asc_mmad can continuously write to the L0C Buffer in the K iteration loop.
    // Set the last iteration to ENABLE_UPDATE to ensure that asc_copy_l0c2gm can read the L0C Buffer.
    const auto flag = (i + 1 == k_round)
        ? asc_unit_flag_mode::ENABLE_UPDATE
        : asc_unit_flag_mode::ENABLE_KEEP;
    asc_mmad(c, a, b, m, k_tile, n, flag, false, false, i == 0 /* Clear only on the first iteration. */);
    if ((m / 16) * (n / 16) < 10) {
        asc_sync_pipe(PIPE_M);
    }
}

asc_set_l0c_copy_nz_para(1, 0, 0);
asc_copy_l0c2gm(c_gm, c, n, m, n, m,
    asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
    asc_unit_flag_mode::ENABLE_UPDATE, asc_quant_mode::NoQuant,
    asc_relu_pre_mode::NONE, false, true, false, false);
```
