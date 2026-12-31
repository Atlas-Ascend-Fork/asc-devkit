# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:31:16.276Z pushedAt=2026-12-29T08:12:46.182Z nl=2 -->

## Reg Data Move-Out Overview

The Reg data move-out API is used to write data from a vector data register, mask register, or unaligned register to the Unified Buffer (UB). The API is used within a Vector Function (a function marked with `__simd_vf__`) and takes effect only on the AIV.

### Key Features

#### Comparison of Aligned Continuous Move-Out Modes

Four address offset modes are provided below. Each mode uses two inputs of length 1024 and data type `half` as an example, performs element-wise addition, and continuously writes the result to the UB. A single iteration processes 128 elements, with 8 iterations in total, and the final result is `dst[i] = src0[i] + src1[i]`.

**Table 1** Comparison of aligned continuous move-out modes

| Scenario | Move-Out Mode | Destination Address Maintenance | Applicable Scenarios |
| --- | --- | --- | --- |
| Scenario 1 | User manual offset address move-out | The caller calculates the destination address for each move-out through pointer arithmetic. | The destination address offset rule is simple, and the address must be explicitly controlled by the user. |
| Scenario 2 | Immediate offset move-out through the API | A fixed element offset relative to the destination base address is passed in as an `int32_t` parameter. | The offset is determined at compile time, and there is no need to modify the destination address pointer. |
| Scenario 3 | Address register offset move-out | `addr_reg` is generated through [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md), and the hardware updates the offset during iteration. | The offset changes with iteration within a Hardware Loop. |
| Scenario 4 | Post Update move-out | `asc_storealign_postupdate` auto-updates the destination address pointer after each move-out. | Continuous move-out without the need for the user to manually maintain the destination address. |

##### User Manual Offset Address Move-Out

Call the continuous aligned move-out mode of `asc_storealign`. The destination address is calculated as `dst + i * one_repeat_size`, where `one_repeat_size` is 128 `half` elements.

```cpp
vector_half src0_reg;
vector_half src1_reg;
vector_half dst_reg;
vector_bool mask = asc_create_mask_b16(PAT_ALL);
for (uint16_t i = 0; i < repeat_times; ++i) {
    asc_loadalign(src0_reg, src0 + i * one_repeat_size);
    asc_loadalign(src1_reg, src1 + i * one_repeat_size);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign(dst + i * one_repeat_size, dst_reg, mask);
}
```

##### Immediate Offset Move-Out Through the API

Call the immediate offset move-out mode of `asc_storealign`. `offset` is relative to the `dst` base address, in units of elements. In this example, the offset for 8 move-outs is calculated as `i * 128`, covering 1024 `half` elements.

```cpp
vector_half src0_reg;
vector_half src1_reg;
vector_half dst_reg;
vector_bool mask = asc_create_mask_b16(PAT_ALL);
constexpr uint16_t REPEAT_TIMES = 8;
for (uint16_t i = 0; i < REPEAT_TIMES; ++i) {
    asc_loadalign(src0_reg, src0 + i * one_repeat_size);
    asc_loadalign(src1_reg, src1 + i * one_repeat_size);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign(dst, dst_reg, i * 128, mask);
}
```

##### Address Register Offset Move-Out

Call the address register offset move-out mode of `asc_storealign`. `addr_reg` must be assigned and used in the innermost loop, with the offset in units of elements.

```cpp
vector_half src0_reg;
vector_half src1_reg;
vector_half dst_reg;
vector_bool mask;
addr_reg offset;
for (uint16_t i = 0; i < repeat_times; ++i) {
    offset = asc_update_addr_reg_b16(one_repeat_size);
    mask = asc_update_mask_b16(output_length);
    asc_loadalign(src0_reg, src0, offset);
    asc_loadalign(src1_reg, src1, offset);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign(dst, dst_reg, offset, mask);
}
```

##### Post Update Move-Out

Call the immediate offset move-out mode of `asc_storealign_postupdate`. The destination address is passed in by reference, and the API updates it backward by `one_repeat_size` elements after each move-out.

```cpp
vector_half src0_reg;
vector_half src1_reg;
vector_half dst_reg;
vector_bool mask;
for (uint16_t i = 0; i < repeat_times; ++i) {
    mask = asc_update_mask_b16(output_length);
    asc_loadalign_postupdate(src0_reg, src0, one_repeat_size);
    asc_loadalign_postupdate(src1_reg, src1, one_repeat_size);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign_postupdate(dst, dst_reg, one_repeat_size, mask);
}
```

## API List

### Vector Data Register Move-Out

#### Aligned Move-Out

The destination address alignment requirement of the aligned move-out API varies by API, and not all of them require 32-byte alignment. When an API with an offset is used, the actual access address after the offset is applied must also satisfy the alignment requirement in the table.

**Table 2** Vector data register aligned move-out APIs

| API Name | Mode | API Description | Destination Address Alignment Requirement | Finest-grained Common Header File |
| --- | --- | --- | --- | --- |
| [asc_storealign](asc_storealign.md) | Continuous aligned move-out | Continuously writes the data of one VL (256 bytes) of a vector data register to the UB according to `mask`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign](asc_storealign.md) | Immediate offset move-out | Writes the data of one VL to `dst + offset` according to `mask`, where `offset` is in units of elements. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign](asc_storealign.md) | Address register offset move-out | Writes the data of one VL to the offset address specified by `addr_reg` according to `mask`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign](asc_storealign_uncontinue.md) | Non-continuous aligned move-out | Configures the write positions of 8 DataBlocks according to `block_stride` and `repeat_stride`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_postupdate](asc_storealign_postupdate.md) | Immediate offset Post Update move-out | Continuously moves out one VL according to `mask` and auto-updates the destination address pointer by the element offset. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_postupdate](asc_storealign_postupdate_uncontinue.md) | Non-continuous aligned Post Update move-out | Configures the write positions of 8 DataBlocks according to the stride and auto-updates the destination address pointer in units of 32 bytes. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_1st](asc_storealign_1st.md) | First element move-out | Writes the first element of the vector data register to the UB. | `dtype` aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_1st](asc_storealign_1st.md) | First element immediate offset move-out | Writes the first element to `dst + offset`, where `offset` is in units of elements. | `dtype` aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_1st](asc_storealign_1st.md) | First element address register offset move-out | Writes the first element to the offset address specified by `addr_reg`. | `dtype` aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_1st_postupdate](asc_storealign_1st_postupdate.md) | First element Post Update move-out | After moving out the first element, auto-updates the destination address pointer by the element offset. | `dtype` aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_intlv](asc_storealign_intlv.md) | Interleaved continuous move-out | Interleaves two vector data registers by element and moves them out, with a single move-out amount of `2 x VL` (512 bytes). | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_intlv](asc_storealign_intlv.md) | Interleaved immediate offset move-out | Interleaves two registers and writes them to `dst + offset`, where `offset` is in units of elements. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_intlv](asc_storealign_intlv.md) | Interleaved address register offset move-out | Interleaves two registers and writes them to the offset address specified by `addr_reg`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed continuous move-out | Compresses the lower half of the bits of the valid elements according to `mask` and writes them to the UB. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed immediate offset move-out | Writes the compressed result to `dst + offset`, where `offset` is in units of elements. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed address register offset move-out | Writes the compressed result to the offset address specified by `addr_reg`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_postupdate](asc_storealign_pack_postupdate.md) | Compressed Post Update move-out | After compressed move-out, auto-updates the destination address pointer by the element offset. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_quarter](asc_storealign_pack_quarter.md) | Quarter Pack continuous move-out | Compresses the lower 8 bits of the valid 32-bit elements according to `mask` and writes them to the UB. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_quarter](asc_storealign_pack_quarter.md) | Quarter Pack immediate offset move-out | Writes the Quarter Pack compressed result to `dst + offset`, where `offset` is in units of elements. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_quarter](asc_storealign_pack_quarter.md) | Quarter Pack address register offset move-out | Writes the Quarter Pack compressed result to the offset address specified by `addr_reg`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_quarter_postupdate](asc_storealign_pack_quarter_postupdate.md) | Quarter Pack Post Update move-out | After Quarter Pack compressed move-out, auto-updates the destination address pointer by the element offset. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_store](asc_store.md) | Continuous move-out | Moves out the entire vector data register, with a single move-out amount of one VL. For 32-byte aligned scenarios, `asc_storealign` is recommended; for non-32-byte aligned scenarios, `asc_storeunalign` is recommended. | `dtype` aligned. | `c_api/composite/storeunalign_composite.h` |
| [asc_store](asc_store.md) | Move out with a move-out count | Moves out the first `count` elements of the vector data register. For 32-byte aligned scenarios, `asc_storealign` is recommended; for non-32-byte aligned scenarios, `asc_storeunalign` is recommended. | `dtype` aligned. | `c_api/composite/storeunalign_composite.h` |

#### Unaligned Move-Out

The `asc_storeunalign*` APIs temporarily store the tail block in the unaligned register `vector_store_unalign` and move out the temporarily stored tail block through the post-processing API. The same unaligned register must be reused in continuous calls; the post-processing API must also reuse this register with the preceding main move-out API.

**Table 3** Vector data register unaligned move-out APIs

| API Name | Mode | API Description | Destination Address Alignment Requirement | Post-Processing API Used With | Finest-grained Common Header File |
| --- | --- | --- | --- | --- | --- |
| [asc_storeunalign](asc_storeunalign.md) | Move out with a move-out count | Moves out the first `count` elements; the main block is written to the UB, and the tail block is temporarily stored in the unaligned register. The destination address is manually updated by the user. | `dtype` aligned, no need for 32-byte alignment. | The immediate offset move-out mode of [asc_storeunalign_post](asc_storeunalign_post.md). | `c_api/reg_compute/store/storeunalign.h` |
| [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md) | Immediate offset Post Update move-out | Moves out the first `count` elements and auto-updates the destination address pointer by `count` elements; the tail block is temporarily stored in the unaligned register. | `dtype` aligned, no need for 32-byte alignment. | [asc_storeunalign_post_postupdate](asc_storeunalign_post_postupdate.md). | `c_api/reg_compute/store/storeunalign.h` |
| [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md) | Address register offset Post Update move-out | Moves out one VL at a fixed amount, using and auto-updating the destination address offset represented by `addr_reg& count`; the tail block is temporarily stored in the unaligned register. | `dtype` aligned, no need for 32-byte alignment. | The address register offset move-out mode of [asc_storeunalign_post](asc_storeunalign_post.md). | `c_api/reg_compute/store/storeunalign.h` |

### Mask Register Move-Out

#### Aligned Move-Out

The mask register aligned move-out does not support configuring an additional mask. In direct move-out, 32 bytes of mask data are written out; in compressed move-out, 1 bit is discarded at intervals of 1 bit, and the retained bits are continuously written to the UB.

**Table 4** Mask register aligned move-out APIs

| API Name | Mode | API Description | Destination Address Alignment Requirement | Finest-grained Common Header File |
| --- | --- | --- | --- | --- |
| [asc_storealign](asc_storealign.md) | Continuous aligned move-out | Directly writes 32 bytes of mask register data to the UB. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign](asc_storealign.md) | Immediate offset move-out | Writes the mask data to `dst + offset`, where `offset` is in units of bytes. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign](asc_storealign.md) | Address register offset move-out | Writes the mask data to the offset address specified by `addr_reg`. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_postupdate](asc_storealign_postupdate.md) | Immediate offset Post Update move-out | After directly moving out the mask data, auto-updates the destination address pointer by the byte offset. | 32-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed continuous move-out | Discards 1 bit at intervals of 1 bit, compresses the retained bits, and writes them to the UB. | 16-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed immediate offset move-out | Writes the compressed result to `dst + offset`, where `offset` is in units of bytes. | 16-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack](asc_storealign_pack.md) | Compressed address register offset move-out | Writes the compressed result to the offset address specified by `addr_reg`. | 16-byte aligned. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_pack_postupdate](asc_storealign_pack_postupdate.md) | Compressed Post Update move-out | After compressed move-out, auto-updates the destination address pointer by the byte offset. | 16-byte aligned. | `c_api/reg_compute/store/storealign.h` |

#### Unaligned Move-Out

The mask register unaligned move-out also requires `vector_store_unalign` to assist in saving the tail block, moves out the temporarily stored tail block through the post-processing API, and reuses this register during post-processing.

**Table 5** Mask register unaligned move-out APIs

| API Name | Mode | API Description | Destination Address Alignment Requirement | Post-Processing API Used With | Finest-grained Common Header File |
| --- | --- | --- | --- | --- | --- |
| [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md) | Mask register Post Update move-out | For a `uint16_t` destination address, extracts the LSB every 2 bits and packs them into 16 bytes; for a `uint32_t` destination address, extracts the LSB every 4 bits and packs them into 8 bytes. After move-out, the destination address pointer is auto-updated, and the tail block is temporarily stored in the unaligned register. | 16-byte aligned for a `uint16_t` destination address; 8-byte aligned for a `uint32_t` destination address. | The immediate offset move-out mode of [asc_storeunalign_post](asc_storeunalign_post.md). | `c_api/reg_compute/store/storeunalign.h` |

### Compressed State Move-Out

**Table 6** Compressed state move-out APIs

| API Name | API Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_storealign_squeeze_status](asc_storealign_squeeze_status.md) | Writes the number of valid data bytes saved in the AR special register after the compression operation to the UB, supporting both no-offset and byte-offset forms. | `c_api/reg_compute/store/storealign.h` |
| [asc_storealign_squeeze_status_postupdate](asc_storealign_squeeze_status_postupdate.md) | Writes the number of valid data bytes saved in the AR special register after the compression operation to the UB, and auto-updates the destination address pointer by the byte offset. | `c_api/reg_compute/store/storealign.h` |
