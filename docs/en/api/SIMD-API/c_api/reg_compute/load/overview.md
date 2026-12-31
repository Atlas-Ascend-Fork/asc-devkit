# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:18:00.894Z pushedAt=2026-12-29T08:12:46.161Z nl=2 -->

## Reg Data Move-In Overview

The Reg data load APIs are used to load data from the Unified Buffer (UB) into vector data registers, mask registers, or unaligned registers. These APIs take effect only on the AIV and must be called within a Vector Function (a function marked with `__simd_vf__`).

### General Constraints

- For the general constraints of Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The actual read address in each functional mode must satisfy the address alignment requirements in the [API List](#api-list), and the actual read range must be within the UB address space without exceeding the boundary; otherwise, an error is reported.
- The UB capacity is capped at 256 KB, and the capacity available to you varies with compilation options and programming scenarios. After the UB address offset, the address must not exceed the actually available capacity; otherwise, an error is reported. For details, refer to [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- If this instruction has a data dependency with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Key Features

#### Comparison of Aligned Continuous Load Modes

Aligned continuous load provides four source address maintenance modes. In the following examples, source data with a length of 1024 and a data type of `half` is continuously loaded into vector data registers and then written to the UB. Each iteration processes 128 elements, with 8 iterations in total, and the final result is `dst[i] = src[i]` in all cases.

**Table 1** Comparison of aligned continuous move-in modes

| Scenario | Move-In Mode | Source Address Maintenance Method | Applicable Scenarios |
| --- | --- | --- | --- |
| Scenario 1 | Continuous aligned load | The caller calculates the source address for each load through pointer arithmetic. | The source address offset rule is simple, and the address needs to be explicitly controlled by the user. |
| Scenario 2 | Immediate offset load | The element offset relative to the source base address is passed as an `int32_t` parameter, and the API does not modify the source address pointer. | The source base address needs to be retained, and the offset is specified by an ordinary integer. |
| Scenario 3 | Address register offset load | `addr_reg` is generated through [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md), and the hardware updates the offset during iteration. | The offset changes with iteration within a Hardware Loop. |
| Scenario 4 | Post Update load | `asc_loadalign_postupdate` automatically updates the source address pointer after each load. | Continuous load without the need for the user to manually maintain the source address. |

##### Continuous Aligned Move-In

Calls the continuous aligned load form of `asc_loadalign`. The source address is calculated as `src + i * one_repeat_size`, where `one_repeat_size` is 128 `half` elements.

```cpp
__simd_vf__ inline void load_align_continuous_vf(__ubuf__ half* dst, __ubuf__ half* src,
                                                 uint16_t one_repeat_size, uint16_t repeat_times)
{
    vector_half data_reg;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < repeat_times; ++i) {
        asc_loadalign(data_reg, src + i * one_repeat_size);
        asc_storealign(dst + i * one_repeat_size, data_reg, mask);
    }
}
```

##### Immediate Offset Move-In

Calls the immediate offset load mode of `asc_loadalign`. `offset` is relative to the `src` base address, in units of elements; in this example, the offset for each load is calculated as `i * one_repeat_size`.

```cpp
__simd_vf__ inline void load_align_immediate_offset_vf(__ubuf__ half* dst, __ubuf__ half* src,
                                                       uint16_t one_repeat_size, uint16_t repeat_times)
{
    vector_half data_reg;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < repeat_times; ++i) {
        asc_loadalign(data_reg, src, i * one_repeat_size);
        asc_storealign(dst + i * one_repeat_size, data_reg, mask);
    }
}
```

##### Address Register Offset Move-In

Calls the address register offset load mode of `asc_loadalign`. `addr_reg` must be assigned and used in the innermost loop, and in b16 mode the offset unit is elements.

```cpp
__simd_vf__ inline void load_align_addr_reg_offset_vf(__ubuf__ half* dst, __ubuf__ half* src,
                                                      uint16_t one_repeat_size, uint16_t repeat_times)
{
    vector_half data_reg;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    addr_reg offset;
    for (uint16_t i = 0; i < repeat_times; ++i) {
        offset = asc_update_addr_reg_b16(one_repeat_size);
        asc_loadalign(data_reg, src, offset);
        asc_storealign(dst + i * one_repeat_size, data_reg, mask);
    }
}
```

##### Post Update Move-In

Calls the immediate offset load mode of `asc_loadalign_postupdate`. The source address is passed by reference, and the API updates it backward by `one_repeat_size` elements after each load.

```cpp
__simd_vf__ inline void load_align_post_update_vf(__ubuf__ half* dst, __ubuf__ half* src,
                                                  uint16_t one_repeat_size, uint16_t repeat_times)
{
    vector_half data_reg;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < repeat_times; ++i) {
        asc_loadalign_postupdate(data_reg, src, one_repeat_size);
        asc_storealign(dst + i * one_repeat_size, data_reg, mask);
    }
}
```

#### Unaligned Movement Features

Unaligned transfer is used for continuous data load or store scenarios where the valid start address satisfies dtype alignment but not 32-byte alignment. Both load and store use the [unaligned register](../../defs/type/data_type_definition.md#unaligned-register) to save data that crosses the 32-byte boundary, ensuring the integrity of continuous data.

##### Unaligned Move-In Principle

Unaligned load caches the preceding data of the 32-byte block where the start address is located in the unaligned register, and then concatenates it with the subsequently read data to obtain VL-length data starting from the valid start address.

**Figure 1** Unaligned load diagram<a id="fig-loadunalign"></a>

![Unaligned move-in diagram](../../../../figures/capi_loadunalign.png "Unaligned move-in diagram")

Let the valid start byte address be `src_start_addr`. Align it toward lower addresses to 32 bytes to obtain `aligned_src_start_addr`. The process is as follows:

1. Call [asc_loadunalign_pre](asc_loadunalign_pre.md) to cache the data in the range `[aligned_src_start_addr, aligned_src_start_addr + 32)` into the unaligned register.
2. Call [asc_loadunalign](asc_loadunalign.md) or [asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) to concatenate the preceding cache with the subsequently read data, obtain the data in the range `[src_start_addr, src_start_addr + VL)`, and write it into the vector data register. `asc_loadunalign_postupdate` also updates the unaligned register to cache the preceding data required for the next continuous load.

The actual access covers the 32-byte range aligned toward lower addresses. Therefore, in addition to the valid start address satisfying dtype alignment, the aligned read range must also be within the UB address space.

**Table 2** Coordination of unaligned load APIs

| Main Move-In Mode | Supporting API | Description |
| --- | --- | --- |
| [asc_loadunalign](asc_loadunalign.md) | [asc_loadunalign_pre](asc_loadunalign_pre.md) | The user manually updates the source address. The preprocessing API must be called before each load, and both APIs must use the same source address. |
| Immediate offset mode of [asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) | [asc_loadunalign_pre](asc_loadunalign_pre.md) | The API automatically updates the source address. Call the preprocessing API before the first load; subsequent continuous loads can reuse the updated unaligned register. If the source address is modified separately, preprocessing must be performed again. |
| Address register offset mode of [asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) | [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md), [asc_loadunalign_pre](asc_loadunalign_pre.md) | The API automatically updates the address register offset. In each loop iteration, the start offset is generated first, and then preprocessing is performed using the same source address and offset. Continuous loads within an iteration can reuse the updated unaligned register. If the source address or offset is modified separately, preprocessing must be performed again. |

##### Unaligned Move-Out Principle

Unaligned store writes continuous data in the vector data register to a UB address that is not 32-byte aligned. Each main store writes the main block that can be directly written to the UB, and saves the data at the end that cannot form a 32-byte aligned block in the unaligned register. During subsequent continuous stores, the API concatenates the tail block with the start data of the current main block and writes it to the UB, and then updates the current tail block.

Before the first store, the unaligned register does not need to be initialized. During continuous calls, the same unaligned register must be reused. If the previous tail block is not continuous with the current main block, the post-processing API must be called before the next main store to complete the write of the previous tail block.

**Figure 2** Unaligned store diagram (first store)<a id="fig-storeunalign-empty"></a>

![Unaligned store diagram (first store)](../../../../figures/capi_storeunalign_1.png "Unaligned store diagram (first store)")

During the first store, there is no previous tail block data in the unaligned register. The main store API writes the data in the vector data register that can be directly written to the UB, and saves the end data to the unaligned register. After the post-processing API is called, the tail block data is written to the UB.

**Figure 3** Unaligned store diagram (continuous store)<a id="fig-storeunalign-cached"></a>

![Unaligned store diagram (continuous store)](../../../../figures/capi_storeunalign_2.png "Unaligned store diagram (continuous store)")

During subsequent continuous stores, the main store API concatenates the previous tail block in the unaligned register with the main block data in the current vector data register and writes it to the UB, and then updates the current tail block to the unaligned register. After the continuous store ends, the post-processing API is called to write the last cached tail block.

**Table 3** Coordination of unaligned move-out APIs

| Main Move-Out Mode | Supporting API | Description |
| --- | --- | --- |
| [asc_storeunalign](../store/asc_storeunalign.md) | [asc_storeunalign_post](../store/asc_storeunalign_post.md) | The user manually updates the destination address. |
| Immediate offset mode of [asc_storeunalign_postupdate](../store/asc_storeunalign_postupdate.md) | [asc_storeunalign_post_postupdate](../store/asc_storeunalign_post_postupdate.md) | The API automatically updates the destination address. |
| Address register offset mode of [asc_storeunalign_postupdate](../store/asc_storeunalign_postupdate.md) | [asc_storeunalign_post](../store/asc_storeunalign_post.md) | The main store and post-processing APIs must reuse the same unaligned register and address register. |

##### Unaligned Move-In and Move-Out Example

The following figure uses `uint32_t` data as an example to show the process of continuous unaligned load followed by continuous unaligned store. Both the load preprocessing initialization and the store post-processing are outside the loop: during continuous load, the unaligned register updated by `asc_loadunalign_postupdate` can be used for the next load; during continuous store, `asc_storeunalign_postupdate` saves the tail block in the unaligned register, which is written back uniformly after the last loop iteration ends.

**Figure 4** Continuous unaligned move-in and move-out example<a id="fig-loadstoreunalign"></a>

![Continuous unaligned move-in and move-out example](../../../../figures/capi_loadunalign_storeunalign.png "Continuous unaligned move-in and move-out example")

```c
__simd_vf__ inline void load_store_unalign_vf(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src,
                                              uint32_t count, uint16_t repeat_times)
{
    vector_load_unalign ureg0;
    vector_store_unalign ureg1;
    vector_uint32_t data_reg;
    // Initialize the unaligned load. This needs to be called only once before the loop starts.
    asc_loadunalign_pre(ureg0, src);
    for (uint16_t i = 0; i < repeat_times; ++i) {
        asc_loadunalign_postupdate(data_reg, ureg0, src, count);
        asc_storeunalign_postupdate(dst, ureg1, data_reg, count);
    }
    // Perform post-processing for the unaligned store. This needs to be called only once after the loop ends.
    asc_storeunalign_post_postupdate(dst, ureg1, 0);
}
```

The transfer steps are as follows:

1. ① in the figure: Before the loop starts, `asc_loadunalign_pre` caches the data of the 32-byte block where the source address is located into `ureg0`, preparing the preceding data for the first unaligned load.
2. ② in the figure: In the first loop iteration, `asc_loadunalign_postupdate` is called to concatenate the preceding data in `ureg0` with the subsequently read data into a VL-length `data_reg`, and updates `ureg0` and `src`.
3. ③ in the figure: `asc_storeunalign_postupdate` is called for the first time to write the main block data in `data_reg` that can be directly written to the UB, cache the tail block into `ureg1`, and update `dst`.
4. ④ in the figure: In subsequent loop iterations, `asc_loadunalign_postupdate` is called again to reuse the updated `ureg0` and `src` to complete the next load, and updates both again.
5. ⑤ in the figure: `asc_storeunalign_postupdate` is called subsequently to concatenate the previous tail block in `ureg1` with the main block data in the current `data_reg` and write it to the UB, and then updates the current tail block to `ureg1` and updates `dst`.
6. ⑥ in the figure: After the loop ends, `asc_storeunalign_post_postupdate` writes the last cached tail block in `ureg1` to the UB, completing the continuous unaligned store.

In the example, `count` is the number of elements transferred each time. `src` and `dst` are automatically updated by the load and store APIs respectively, and their respective unaligned registers must be reused within the loop. `count` must not exceed the number of elements that a single vector data register can hold, and the load and store address ranges must be within the actually available UB space.

#### Movement of the b64 Data Type

The following APIs support the b64 data type.

**Table 4** APIs that support the b64 data type

| Supported Data Types | API |
| --- | --- |
| `int64_t`, `uint64_t` | [asc_loadalign](asc_loadalign.md)<br>[asc_loadalign_postupdate](asc_loadalign_postupdate.md) |
| `int64_t` | [asc_load](asc_load.md)<br>[asc_loadunalign_pre](asc_loadunalign_pre.md)<br>[asc_loadunalign](asc_loadunalign.md)<br>[asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) |

When `asc_loadalign`, `asc_loadunalign_pre`, or `asc_loadunalign_postupdate` accesses b64 data through the address register, use [asc_update_addr_reg_b32](../reg_addr_reg/asc_update_addr_reg.md) to generate the address register. Each dimension offset of this API is in units of 4 bytes. Therefore, when an offset of N b64 elements is expected, the corresponding parameter should be set to `2 × N`. The `inc` of `asc_loadunalign_postupdate` is in units of the number of elements of the source data type. When advancing N b64 elements each time is expected, it should be set to N, with no need to multiply by 2.

In the non-contiguous aligned move-in mode of `asc_loadalign` and `asc_loadalign_postupdate`, when processing `int64_t` data, the mask creation API does not support b64 mode. First use [asc_create_mask_b32](../reg_mask/asc_create_mask.md) to create a b32 mask, and then use [asc_unpack_lower](../reg_permute_sel/asc_unpack.md) to expand it into the mask corresponding to b64 data. In the expanded mask, every 8 consecutive bits form a group, and only the lowest bit of each group is valid, which controls one b64 element.

The following example uses `asc_loadalign` to demonstrate how to construct a b64 mask and how to convert the address register offset.

```cpp
vector_int64_t src_reg;
vector_bool mask_b32 = asc_create_mask_b32(PAT_ALL);
vector_bool mask_b64;
asc_unpack_lower(mask_b64, mask_b32);
addr_reg load_offset;
addr_reg store_offset;
for (uint16_t i = 0; i < repeatTimes; ++i) {
    load_offset = asc_update_addr_reg_b32(elements_vl * 2);
    // After storing to UB, the data type is B32, so the offset does not need to be multiplied by 2.
    store_offset = asc_update_addr_reg_b32(elements_vl);
    asc_loadalign(src_reg, input, load_offset);
    asc_storealign_pack(output, src_reg, store_offset, mask_b64);
}
```

## API List

Select the appropriate API based on the data access mode, the data layout after load, and whether the address needs to be auto-updated.

### Vector Data Register Move-In

#### Aligned Move-In

**Table 5** Vector data register aligned move-in APIs

| API Name | Mode | API Description | Address Alignment Requirement | Finest-grained Common Header File |
| --- | --- | --- | --- | --- |
| [asc_loadalign](asc_loadalign.md) | Continuous aligned load | Continuously load data of VL length, with the source address updated by the user. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign](asc_loadalign.md) | immediate offset load mode | Load data of VL length after offsetting a specified distance from the source start address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign](asc_loadalign.md) | address register offset load mode | Load data of VL length at the offset specified by the address register. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign](asc_loadalign_uncontinue.md) | non-contiguous aligned move-in mode | Non-contiguously load 8 DataBlocks at the configured DataBlock stride. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_postupdate](asc_loadalign_postupdate.md) | immediate offset load mode | Load data of VL length and update the source address by the immediate offset. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_postupdate](asc_loadalign_postupdate_uncontinue.md) | non-contiguous aligned move-in mode | Non-contiguously load 8 DataBlocks and auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_datablock_strided](asc_loadalign_datablock_strided.md) | non-contiguous aligned move-in mode | Non-contiguously load 8 DataBlocks at the configured DataBlock stride and return the result via the return value. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_datablock](asc_loadalign_brc_datablock.md) | aligned load mode | Broadcast one DataBlock to the entire vector data register. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_datablock](asc_loadalign_brc_datablock.md) | immediate offset load mode | Read one DataBlock from immediate offset position and broadcast it. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_datablock](asc_loadalign_brc_datablock.md) | address register offset load mode | Read one DataBlock at register offset position and broadcast it. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_datablock_postupdate](asc_loadalign_brc_datablock_postupdate.md) | Post Update load mode | Broadcast one DataBlock to the entire vector data register and auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem](asc_loadalign_brc_elem.md) | aligned load mode | Broadcast one element to the entire vector data register. | aligned by `dtype` | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem](asc_loadalign_brc_elem.md) | immediate offset load mode | Read one element from immediate offset position and broadcast it. | aligned by `dtype` | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem](asc_loadalign_brc_elem.md) | address register offset load mode | Read one element at register offset position and broadcast it. | aligned by `dtype` | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem_postupdate](asc_loadalign_brc_elem_postupdate.md) | Post Update load mode | Broadcast one element to the entire vector data register and auto-update the source address. | aligned by `dtype` | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem2datablock](asc_loadalign_brc_elem2datablock.md) | aligned load mode | Continuously read 8 elements and broadcast each element to one DataBlock. | 16 bytes for b16, 32 bytes for b32 | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem2datablock](asc_loadalign_brc_elem2datablock.md) | immediate offset load mode | Read 8 elements from immediate offset position and broadcast each to one DataBlock. | 16 bytes for b16, 32 bytes for b32 | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem2datablock](asc_loadalign_brc_elem2datablock.md) | address register offset load mode | Read 8 elements at register offset position and broadcast each to one DataBlock. | 16 bytes for b16, 32 bytes for b32 | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_brc_elem2datablock_postupdate](asc_loadalign_brc_elem2datablock_postupdate.md) | Post Update load mode | Continuously read and broadcast 8 elements, and auto-update the source address. | 16 bytes for b16, 32 bytes for b32 | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_deintlv](asc_loadalign_deintlv.md) | aligned load mode | Read data of 2×VL length and write it to two vector data registers after deinterleaving. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_deintlv](asc_loadalign_deintlv.md) | immediate offset load mode | Read data from immediate offset position and deinterleave it. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_deintlv](asc_loadalign_deintlv.md) | address register offset load mode | Read data at register offset position and deinterleave it. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_deintlv_postupdate](asc_loadalign_deintlv_postupdate.md) | Post Update load mode | Read data, deinterleave it into two vector data registers, and simultaneously auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | aligned load mode | Read data of 2×VL length and reserve even-indexed elements. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | immediate offset load mode | Read data from immediate offset position and perform 2x downsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | address register offset load mode | Read data at register offset position and perform 2x downsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample_postupdate](asc_loadalign_downsample_postupdate.md) | Post Update load mode | Read data, perform 2x downsampling, and simultaneously auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | aligned load mode | Read data of VL/2 length and repeat each element twice. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | immediate offset load mode | Read data from immediate offset position and perform 2x upsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | address register offset load mode | Read data at register offset position and perform 2x upsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample_postupdate](asc_loadalign_upsample_postupdate.md) | Post Update load mode | Read data, perform 2x upsampling, and simultaneously auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack](asc_loadalign_unpack.md) | aligned load mode | Read data of VL/2 length and append one 0 after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack](asc_loadalign_unpack.md) | immediate offset load mode | Read data from immediate offset position and append one 0 after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack](asc_loadalign_unpack.md) | address register offset load mode | Read data at register offset position and append one 0 after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack_postupdate](asc_loadalign_unpack_postupdate.md) | Post Update load mode | Read data of VL/2 length, append one 0 after each source element, and auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack4](asc_loadalign_unpack4.md) | aligned load mode | Read data of VL/4 length and append three 0s after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack4](asc_loadalign_unpack4.md) | immediate offset load mode | Read data from immediate offset position and append three 0s after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack4](asc_loadalign_unpack4.md) | address register offset load mode | Read data at register offset position and append three 0s after each source element. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_unpack4_postupdate](asc_loadalign_unpack4_postupdate.md) | Post Update load mode | Read data of VL/4 length, append three 0s after each source element, and auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |

#### Unaligned Move-In

**Table 6** Vector data register unaligned move-in APIs

| API Name | Mode | API Description | Address Alignment Requirement | Finest-grained Common Header File |
| --- | --- | --- | --- | --- |
| [asc_load](asc_load.md) | continuous unaligned load mode | Load data of VL length, with the source address updated by the user. This API is an ease-of-use API. | aligned by `dtype` | `c_api/composite/loadunalign_composite.h` |
| [asc_loadunalign_pre](asc_loadunalign_pre.md) | source address preprocessing mode | Initialize the unaligned register based on the source address. | aligned by `dtype` | `c_api/reg_compute/load/loadunalign.h` |
| [asc_loadunalign_pre](asc_loadunalign_pre.md) | address register offset preprocessing mode | Initialize the unaligned register based on the source address and the address register offset. | aligned by `dtype` | `c_api/reg_compute/load/loadunalign.h` |
| [asc_loadunalign](asc_loadunalign.md) | continuous unaligned load mode | Load data of VL length using the preprocessing result, with the source address updated by the user. | aligned by `dtype` | `c_api/reg_compute/load/loadunalign.h` |
| [asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) | continuous unaligned load mode | Load a specified number of elements using the preprocessing result, and auto-update the source address and the unaligned register. | aligned by `dtype` | `c_api/reg_compute/load/loadunalign.h` |
| [asc_loadunalign_postupdate](asc_loadunalign_postupdate.md) | address register offset load mode | Load data at register offset position, and auto-update the offset and the unaligned register. | aligned by `dtype` | `c_api/reg_compute/load/loadunalign.h` |

`asc_load` is an ease-of-use API. For performance-critical continuous unaligned load scenarios, use `asc_loadunalign` or `asc_loadunalign_postupdate`.

### Mask Register Move-In

**Table 7** Mask register move-in APIs

| API Name | Mode | API Description | Address Alignment Requirement | Finest-grained Common Header File |
| --- | --- | --- | --- | --- |
| [asc_loadalign](asc_loadalign.md) | Continuous aligned load | Continuously load data of VL/8 length, with the source address updated by the user. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign](asc_loadalign.md) | immediate offset load mode | Load data of VL/8 length after offsetting a specified distance from the source start address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign](asc_loadalign.md) | address register offset load mode | Load data of VL/8 length at the offset specified by the address register. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_postupdate](asc_loadalign_postupdate.md) | immediate offset load mode | Load data of VL/8 length and update the source address by the immediate offset. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_mask](asc_loadalign_mask.md) | Continuous aligned load | Continuously load data of VL/8 length and return the result via the return value. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | aligned load mode | Read data of VL/4 length and reserve even-indexed bits. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | immediate offset load mode | Read data from immediate offset position and perform 2x downsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample](asc_loadalign_downsample.md) | address register offset load mode | Read data at register offset position and perform 2x downsampling. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_downsample_postupdate](asc_loadalign_downsample_postupdate.md) | Post Update load mode | Read data, perform 2x downsampling, and simultaneously auto-update the source address. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_mask_downsample](asc_loadalign_mask_downsample.md) | aligned load mode | Read data of VL/4 length, reserve even-indexed bits, and return the result via the return value. | 32 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | aligned load mode | Read data of VL/16 length and repeat each bit twice. | 16 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | immediate offset load mode | Read data from immediate offset position and perform 2x upsampling. | 16 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample](asc_loadalign_upsample.md) | address register offset load mode | Read data at register offset position and perform 2x upsampling. | 16 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_upsample_postupdate](asc_loadalign_upsample_postupdate.md) | Post Update load mode | Read data, perform 2x upsampling, and simultaneously auto-update the source address. | 16 bytes | `c_api/reg_compute/load/loadalign.h` |
| [asc_loadalign_mask_upsample](asc_loadalign_mask_upsample.md) | aligned load mode | Read data of VL/16 length, repeat each bit twice, and return the result via the return value. | 16 bytes | `c_api/reg_compute/load/loadalign.h` |
