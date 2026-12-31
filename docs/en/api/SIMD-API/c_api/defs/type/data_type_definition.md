# Register Type Definition

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:59:50.922Z pushedAt=2026-12-28T11:33:30.637Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Vector data register

Vector data registers are used to store vector data, and their length is `VL` (Vector Length). On Ascend 950PR&950DT products, `VL` is 256 bytes, which can store `VL / sizeof(dtype)` elements of the `dtype` type. For example, `vector_float` can store `256 / sizeof(float) = 64` elements of the `float` type.

Vector data register types are classified by bit-width category as follows:

**Table 1** Bit-width categories

| Bit-width category | Vector data register type |
| --- | --- |
| b8 | vector_int8_t, vector_uint8_t, vector_int4x2_t, vector_fp4x2_e2m1_t, vector_fp4x2_e1m2_t, vector_hifloat8_t, vector_fp8_e4m3fn_t, vector_fp8_e5m2_t, vector_fp8_e8m0_t |
| b16 | vector_int16_t, vector_uint16_t, vector_half, vector_bfloat16_t |
| b32 | vector_int32_t, vector_uint32_t, vector_float |
| b64 | vector_int64_t, vector_uint64_t |

**Note:**

- `vector_int4x2_t`, `vector_fp4x2_e2m1_t`, and `vector_fp4x2_e1m2_t` are all packed types. Two 4-bit elements share the storage space of one byte, so they are classified into the `b8` bit-width category.

- The upper limit of the number of vector data registers is 32. Register data exceeding the upper limit is written to the reserved 8KB Unified Buffer (UB) space, which may cause performance degradation. The compiler automatically reuses the lifetime of registers and reserved space that have ended; if both are available, registers are reused first.

- The lifetime of a register is limited to within a single Vector Function (VF).

## Mask register

The type of the mask register is `vector_bool`, which is used to select the elements involved in the calculation during vector computation. Its length is `VL / 8`, that is, 32 bytes (256 bits).

As shown in Figure 1, when the operand type is `b8`, each element corresponds to 1 bit of mask; when the operand type is `b16`, each element corresponds to 2 bits of mask, and only the least significant bit (LSB) is valid; when the operand type is `b32`, each element corresponds to 4 bits of mask, and only the least significant bit is valid.

**Figure 1** Mask register

![Mask register](../../../../figures/capi_mask.png)

Each element of a `b64` operand corresponds to 8 bits of mask, and only the least significant bit is valid. Because the mask creation API does not support the `b64` mode, you need to first create a `b32` mask through [asc_create_mask_b32](../../reg_compute/reg_mask/asc_create_mask.md), and then expand it into a `b64` mask through [asc_unpack_lower](../../reg_compute/reg_permute_sel/asc_unpack.md). For example, to create a mask in which all `b64` elements are valid:

```cpp
vector_bool mask_b32 = asc_create_mask_b32(PAT_ALL);
vector_bool mask_b64;
asc_unpack_lower(mask_b64, mask_b32);
```

The mask register supports the following setting methods, which can be selected according to the actual calculation scenario:

**Table 2** Mask register setting methods

| No. | Setting method | Involved API | Description |
| :-- | :------------ | :------------ | :------------ |
| 1 | Set by calling the API | [asc_create_mask](../../reg_compute/reg_mask/asc_create_mask.md) | Specifies the mask mode through parameters, that is, specifies the positions of the elements involved in the calculation. |
| 2 | Set by calling the API | [asc_update_mask](../../reg_compute/reg_mask/asc_update_mask.md) | &bull; When called outside the loop, sets a fixed mask, indicating that the first `count` elements are involved in the calculation in each loop.<br>&bull; When called within the loop, generates the mask for the current loop according to the remaining `count`, and automatically updates `count`. |
| 3 | Move in from UB | [asc_loadalign](../../reg_compute/load/asc_loadalign.md), [asc_loadalign_postupdate](../../reg_compute/load/asc_loadalign_postupdate.md), and other APIs | Moves the mask from UB into the mask register. |
| 4 | Move in from a vector data register | [asc_copy](../../reg_compute/reg_copy/asc_copy.md) | Moves from `vector_uint16_t` or `vector_uint32_t` to the mask register. |

**Note:**

The upper limit of the number of mask registers is 8. Register data exceeding the upper limit is written to the reserved 8KB UB space, which may cause performance degradation. The compiler automatically reuses the lifetime of registers and reserved space that have ended; if both are available, registers are reused first.

## Unaligned Register

Unaligned registers include `vector_load_unalign` and `vector_store_unalign`. These two types of registers serve as buffers for continuously moving unaligned data between UB and vector data registers. In this section, unaligned means that the start address of the data is not aligned to 32 bytes. During the movement, the API caches the first or last block of data through the unaligned register, and then completes the continuous reading or writing of the data.

Before moving data in from an unaligned address, call [asc_loadunalign_pre](../../reg_compute/load/asc_loadunalign_pre.md) to initialize, and then call [asc_loadunalign](../../reg_compute/load/asc_loadunalign.md) or [asc_loadunalign_postupdate](../../reg_compute/load/asc_loadunalign_postupdate.md) to move the data in. When moving data out to an unaligned address, call [asc_storeunalign](../../reg_compute/store/asc_storeunalign.md) or [asc_storeunalign_postupdate](../../reg_compute/store/asc_storeunalign_postupdate.md) first, and then call [asc_storeunalign_post](../../reg_compute/store/asc_storeunalign_post.md) or [asc_storeunalign_post_postupdate](../../reg_compute/store/asc_storeunalign_post_postupdate.md) that matches the move-out mode for post-processing.

**Note:**

The upper limit of the number of `vector_load_unalign` registers and `vector_store_unalign` registers is 4 each. Exceeding the upper limit causes an error.

### Examples

In the following example, each loop handles a complete `VL`.

```cpp
__simd_vf__ inline void neg_vf(__ubuf__ int8_t* dst_addr, __ubuf__ int8_t* src_addr,
                               uint16_t one_repeat_size, uint16_t repeat_count)
{
    vector_int8_t src_reg;
    vector_int8_t dst_reg;
    vector_load_unalign load_unalign_reg;
    vector_store_unalign store_unalign_reg;
    vector_bool mask = asc_create_mask_b8(PAT_ALL);
    asc_loadunalign_pre(load_unalign_reg, src_addr);
    for (uint16_t i = 0; i < repeat_count; ++i) {
        asc_loadunalign_postupdate(src_reg, load_unalign_reg, src_addr, one_repeat_size);
        asc_neg(dst_reg, src_reg, mask);
        asc_storeunalign_postupdate(dst_addr, store_unalign_reg, dst_reg, one_repeat_size);
    }
    asc_storeunalign_post_postupdate(dst_addr, store_unalign_reg, 0);
}
```

## Address Register

The type of the address register is `addr_reg`, which is used to store the address offset. After the address register is generated within the loop through [asc_update_addr_reg](../../reg_compute/reg_addr_reg/asc_update_addr_reg.md), the address register calculates the offset according to the stride set for each layer loop.

The offset calculation formula of `addr_reg` is `offset = Σ(index_i × stride_i)`, where `index_i` is the iteration variable of the `i`-th layer loop, and `stride_i` is the stride of the corresponding loop layer. The offset in the address register is measured in the number of elements. When `asc_update_addr_reg_b8`, `asc_update_addr_reg_b16`, and `asc_update_addr_reg_b32` are called to generate the address register, each element is calculated as 1 byte, 2 bytes, and 4 bytes respectively for the actual address offset.

**Note:**

- `addr_reg` is applicable only to some data movement APIs. Confirm whether it is supported according to the function prototype of the specific API. In addition to using `addr_reg`, you can also directly accumulate the address, or use the Post Update mode to update the address. For the complete data movement methods, see [Reg Aligned Move-In](../../reg_compute/load/load.md#reg-aligned-move-in), [Reg Unaligned Move-In](../../reg_compute/load/load.md#reg-unaligned-move-in), [Reg Aligned Move-Out](../../reg_compute/store/store.md#reg-aligned-move-out), and [Reg Unaligned Move-Out](../../reg_compute/store/store.md#reg-unaligned-move-out).

- When using `addr_reg` for address offset, the actual access address must satisfy the address alignment constraints of the corresponding data movement API.

- `asc_update_addr_reg` does not provide the `b64` mode. When moving `int64_t` or `uint64_t` data, use `asc_update_addr_reg_b32` to generate the address register. One `int64_t` or `uint64_t` element occupies two `b32` offset units, so the inter-dimension offset passed to `asc_update_addr_reg_b32` must be set to twice the expected 64-bit element offset. For example:

    ```cpp
    __simd_vf__ inline void load_int64_vf(__ubuf__ int64_t* src_addr,
                                          uint32_t elements_per_repeat,
                                          uint16_t repeat_count)
    {
        vector_int64_t src_reg;
        addr_reg offset_reg;
        for (uint16_t i = 0; i < repeat_count; ++i) {
            offset_reg = asc_update_addr_reg_b32(elements_per_repeat * 2);
            asc_loadalign(src_reg, src_addr, offset_reg);
        }
    }
    ```

- The upper limit of the number of `addr_reg` is 8. Exceeding 8 may cause performance degradation. The compiler automatically reuses the lifetime of `addr_reg` registers that have ended.

- Limited by the Hardware Loop, `addr_reg` supports at most 4 layer loops.

### Examples<a id="example4"></a>

- Single-parameter version

    ```cpp
    __simd_vf__ inline void add_vf(__ubuf__ int8_t* dst_addr, __ubuf__ int8_t* src0_addr,
                                   __ubuf__ int8_t* src1_addr, uint32_t count,
                                   uint16_t one_repeat_size, uint16_t repeat_count)
    {
        vector_int8_t src0_reg;
        vector_int8_t src1_reg;
        vector_int8_t dst_reg;
        vector_bool mask;
        addr_reg offset_reg;
        for (uint16_t i = 0; i < repeat_count; ++i) {
            offset_reg = asc_update_addr_reg_b8(one_repeat_size);
            mask = asc_update_mask_b8(count);
            asc_loadalign(src0_reg, src0_addr, offset_reg);
            asc_loadalign(src1_reg, src1_addr, offset_reg);
            asc_add(dst_reg, src0_reg, src1_reg, mask);
            asc_storealign(dst_addr, dst_reg, offset_reg, mask);
        }
    }
    ```

- Multi-parameter version (using 4 stride parameters as an example)

    ```cpp
    __simd_vf__ inline void addr_reg_4d_vf(
        __ubuf__ float* dst_addr,
        __ubuf__ float* src_addr,
        uint32_t n_stride,    // N-dimension inter-dimension offset (number of float type elements)
        uint32_t c_stride,    // C-dimension inter-dimension offset (number of float type elements)
        uint32_t h_stride,    // H-dimension inter-dimension offset (number of float type elements)
        uint32_t w_stride,    // W-dimension inter-dimension offset (number of float type elements)
        uint16_t n_count, uint16_t c_count, uint16_t h_count, uint16_t w_count)
    {
        vector_float src_reg, dst_reg;
        vector_bool mask = asc_create_mask_b32(PAT_ALL);
        addr_reg offset_reg;
        for (uint16_t n = 0; n < n_count; ++n) {
            for (uint16_t c = 0; c < c_count; ++c) {
                for (uint16_t h = 0; h < h_count; ++h) {
                    for (uint16_t w = 0; w < w_count; ++w) {
                        offset_reg = asc_update_addr_reg_b32(
                            w_stride, h_stride, c_stride, n_stride);
                        asc_loadalign(src_reg, src_addr, offset_reg);
                        asc_add(dst_reg, src_reg, src_reg, mask);
                        asc_storealign(dst_addr, dst_reg, offset_reg, mask);
                    }
                }
            }
        }
    }
    ```
