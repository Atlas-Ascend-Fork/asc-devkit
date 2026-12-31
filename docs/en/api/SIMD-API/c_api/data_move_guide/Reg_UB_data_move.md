# Reg and UB Data Movement

<!-- npu="950" id1 -->
<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T14:57:47.017Z pushedAt=2026-12-29T08:12:46.112Z nl=1 -->

The Reg data load APIs are used to load data from the Unified Buffer (UB) into vector data registers, mask registers, or unaligned registers. The Reg data store APIs are used to write data from registers back to UB. Both types of APIs take effect only on the AIV and must be called within a Vector Function (a function marked with `__simd_vf__`).

For NPU architecture version 3510, the vector data register length (VL) is 256 bytes and the mask register length is 32 bytes. The number of elements that a single vector data register can hold is determined by the data bit width. For example, b16 holds 128 elements and b32 holds 64 elements. For the complete API modes, address alignment requirements, principle diagrams, and examples, see [Reg Data Move-In Overview](../reg_compute/load/overview.md) and [Reg Data Move-Out Overview](../reg_compute/store/overview.md), respectively. This section summarizes the API selection method by usage scenario.

## API Selection

### Loading from UB to Reg

| API Mode | Representative API | Selection Description |
| --- | --- | --- |
| Contiguous/immediate/address register offset load | [asc_loadalign](../reg_compute/load/asc_loadalign.md) | Loads one VL. The address can be calculated by the caller, or an immediate offset or address register offset can be used. |
| Immediate offset/non-contiguous aligned Post Update load | [asc_loadalign_postupdate](../reg_compute/load/asc_loadalign_postupdate.md) | Auto-updates the source address after loading, suitable for contiguous iteration; does not provide an address register offset prototype. |
| Non-contiguous aligned load | [asc_loadalign](../reg_compute/load/asc_loadalign.md), [asc_loadalign_datablock_strided](../reg_compute/load/asc_loadalign_datablock_strided.md) | Loads 8 DataBlocks non-contiguously according to the configured DataBlock stride. |
| Broadcast load | [asc_loadalign_brc_datablock](../reg_compute/load/asc_loadalign_brc_datablock.md), [asc_loadalign_brc_elem](../reg_compute/load/asc_loadalign_brc_elem.md), [asc_loadalign_brc_elem2datablock](../reg_compute/load/asc_loadalign_brc_elem2datablock.md) | Supports DataBlock broadcast, single-element broadcast, and broadcasting 8 elements to 8 DataBlocks, respectively. |
| Deinterleave/downsample/upsample/unpack load | [asc_loadalign_deintlv](../reg_compute/load/asc_loadalign_deintlv.md), [asc_loadalign_downsample](../reg_compute/load/asc_loadalign_downsample.md), [asc_loadalign_upsample](../reg_compute/load/asc_loadalign_upsample.md), [asc_loadalign_unpack](../reg_compute/load/asc_loadalign_unpack.md), [asc_loadalign_unpack4](../reg_compute/load/asc_loadalign_unpack4.md) | Supports deinterleaving, 2x downsampling, 2x upsampling, half unpacking, and quarter unpacking. |
| Contiguous unaligned load (easy-to-use form) | [asc_load](../reg_compute/load/asc_load.md) | The source address only needs to be aligned to `dtype`. The API completes the contiguous load of one VL. |
| Contiguous unaligned load (high-performance form) | [asc_loadunalign_pre](../reg_compute/load/asc_loadunalign_pre.md), [asc_loadunalign](../reg_compute/load/asc_loadunalign.md), [asc_loadunalign_postupdate](../reg_compute/load/asc_loadunalign_postupdate.md) | Uses `vector_load_unalign` to save data that crosses a 32-byte boundary, suitable for scenarios that require explicit reuse of the unaligned state. |
| Mask register contiguous aligned load | [asc_loadalign](../reg_compute/load/asc_loadalign.md), [asc_loadalign_postupdate](../reg_compute/load/asc_loadalign_postupdate.md), [asc_loadalign_mask](../reg_compute/load/asc_loadalign_mask.md) | Supports direct load, Post Update load, or load via the return value. |
| Mask register downsample/upsample load | [asc_loadalign_downsample](../reg_compute/load/asc_loadalign_downsample.md), [asc_loadalign_downsample_postupdate](../reg_compute/load/asc_loadalign_downsample_postupdate.md), [asc_loadalign_mask_downsample](../reg_compute/load/asc_loadalign_mask_downsample.md), [asc_loadalign_upsample](../reg_compute/load/asc_loadalign_upsample.md), [asc_loadalign_upsample_postupdate](../reg_compute/load/asc_loadalign_upsample_postupdate.md), [asc_loadalign_mask_upsample](../reg_compute/load/asc_loadalign_mask_upsample.md) | Supports 2x downsampling and 2x upsampling, with optional Post Update or return value form. |

### Storing from Reg to UB

| API Mode | Representative API | Selection Description |
| --- | --- | --- |
| Contiguous/immediate/address register offset/non-contiguous aligned store | [asc_storealign](../reg_compute/store/asc_storealign.md) | Writes one VL contiguously according to `mask`, or writes according to the DataBlock stride. |
| Immediate offset/non-contiguous aligned Post Update store | [asc_storealign_postupdate](../reg_compute/store/asc_storealign_postupdate.md) | Auto-updates the destination address after storing, suitable for contiguous iteration; does not provide an address register offset prototype. |
| Store the first element | [asc_storealign_1st](../reg_compute/store/asc_storealign_1st.md), [asc_storealign_1st_postupdate](../reg_compute/store/asc_storealign_1st_postupdate.md) | Writes only the first element of the vector data register to UB, with optional auto-update of the destination address. |
| Interleaved Store | [asc_storealign_intlv](../reg_compute/store/asc_storealign_intlv.md) | Interleaves two vector data registers by element and writes them to UB. |
| Packed store | [asc_storealign_pack](../reg_compute/store/asc_storealign_pack.md), [asc_storealign_pack_quarter](../reg_compute/store/asc_storealign_pack_quarter.md) | Packs the lower half bits of valid elements or the lower 8 bits of 32-bit elements and writes them to UB, respectively. |
| Contiguous store (easy-to-use form) | [asc_store](../reg_compute/store/asc_store.md) | Can store the entire vector data register or the first `count` elements. For specific alignment scenarios, select `asc_storealign` or the unaligned API according to the API documentation. |
| Unaligned move-out | [asc_storeunalign](../reg_compute/store/asc_storeunalign.md), [asc_storeunalign_postupdate](../reg_compute/store/asc_storeunalign_postupdate.md) | Uses `vector_store_unalign` to temporarily store the tail block that cannot be written out immediately, and calls the companion post-processing API after the contiguous store completes. |
| Mask register contiguous aligned store | [asc_storealign](../reg_compute/store/asc_storealign.md), [asc_storealign_postupdate](../reg_compute/store/asc_storealign_postupdate.md) | Supports direct store and Post Update store. |
| Mask register packed store | [asc_storealign_pack](../reg_compute/store/asc_storealign_pack.md), [asc_storealign_pack_postupdate](../reg_compute/store/asc_storealign_pack_postupdate.md) | Discards 1 bit at every 1-bit interval and packs the retained bits before writing them to UB. |
| Mask register unaligned store | [asc_storeunalign_postupdate](../reg_compute/store/asc_storeunalign_postupdate.md) | Extracts the valid bits from the mask register, packs them, and writes them to UB, calling the companion post-processing API after completion. |

## Address Maintenance Mode

For aligned contiguous load and store, the following address maintenance modes can be selected according to the specific API. The selection principle is consistent with the comparison tables in the two existing overviews. Not every API supports all modes simultaneously:

- The caller calculates the address for each access through pointer arithmetic, suitable for scenarios with simple offset rules that require explicit address control.
- An immediate offset relative to the base address is passed to the API, suitable for scenarios where the base address must be retained and the offset can be represented by a normal integer.
- `addr_reg` is generated via [asc_update_addr_reg](../reg_compute/reg_addr_reg/asc_update_addr_reg.md), suitable for scenarios where the offset changes with iteration within a Hardware Loop.
- A Post Update API is used to auto-update the address after the load or store completes.

`asc_loadalign_postupdate` and `asc_storealign_postupdate` support specifying the address update amount only through an immediate parameter, along with their respective non-contiguous aligned prototypes, and do not provide an `addr_reg` parameter. For address register offset, use non-Post-Update APIs such as `asc_loadalign` or `asc_storealign`. The support status of unaligned APIs is subject to the specific prototype.

The offset unit varies with the API and register type. Vector data offsets are usually in elements, mask address offsets may be in bytes, and non-contiguous modes may use DataBlocks. The specific API parameter description shall prevail.

## Unaligned Movement

Unaligned move is used for contiguous data access scenarios where the valid start address satisfies `dtype` alignment but does not satisfy 32-byte alignment. For the detailed principle and coordination relationship, see [Unaligned Move Feature in Reg Data Move-In Overview](../reg_compute/load/overview.md#unaligned-movement-features).

### Unaligned Move-In

`asc_load` is the easy-to-use API for contiguous unaligned load. When explicit reuse of the unaligned state is required, call `asc_loadunalign_pre` first, and then call `asc_loadunalign` or `asc_loadunalign_postupdate`. The normal `asc_loadunalign` requires re-preprocessing before each load. When consecutively calling the immediate offset form of `asc_loadunalign_postupdate`, the unaligned register updated by the API can be reused. If the source address is modified separately, re-preprocessing is required.

Unaligned load accesses the range obtained by aligning the valid start address downward to a 32-byte boundary. Therefore, this range must also be located within the allocated UB space.

### Unaligned Move-Out

The unaligned main store API writes complete blocks to UB and temporarily stores the tail block that is insufficient for alignment in `vector_store_unalign`. During consecutive calls, the same unaligned register must be reused. After completion, call the companion post-processing API according to the following table to write out the last tail block.

| Main Store Method | Companion Post-processing API | Address Maintenance Mode |
| --- | --- | --- |
| [asc_storeunalign](../reg_compute/store/asc_storeunalign.md) | [asc_storeunalign_post](../reg_compute/store/asc_storeunalign_post.md) | The caller updates the destination address. |
| [asc_storeunalign_postupdate](../reg_compute/store/asc_storeunalign_postupdate.md) immediate offset mode | [asc_storeunalign_post_postupdate](../reg_compute/store/asc_storeunalign_post_postupdate.md) | The main API auto-updates the destination address. |
| [asc_storeunalign_postupdate](../reg_compute/store/asc_storeunalign_postupdate.md) address register offset mode | [asc_storeunalign_post](../reg_compute/store/asc_storeunalign_post.md) | The main API auto-updates the address register, which is reused by the main store and post-processing APIs. |

## Constraints

- The actual access address of each mode must satisfy the alignment requirement of the corresponding API, and the actual access range must be located within the available UB space without exceeding the boundary.
- When multiple Reg instructions access overlapping UB regions with read/write conflicts, use [asc_mem_bar](../reg_compute/reg_sync/asc_mem_bar.md) to guarantee the execution order.
- The b64 data type is supported only by some APIs, and its address register offset and mask construction methods differ. For details, see [b64 Data Type Move in Reg Data Move-In Overview](../reg_compute/load/overview.md#movement-of-the-b64-data-type).
- For register types and declaration methods, see [Register Types](../defs/type/reg_data_types.md).

<!-- end id1 -->
