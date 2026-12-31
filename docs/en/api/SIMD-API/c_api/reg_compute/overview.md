# Overview

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:17:06.925Z pushedAt=2026-12-29T08:12:46.155Z nl=2 -->

## Reg Vector Computation Overview

The Reg vector computation C API provides register-level vector computation capabilities for the Reg vector computation architecture. Through this API, you can directly operate the registers involved in vector computation on the chip, achieving greater flexibility and better performance. The Reg vector computation C API is functionally similar to the Memory vector computation C API. However, unlike the Memory vector computation C API, whose input and output data are usually located in the Unified Buffer (UB), the input or output data of the Reg vector computation C API can use vector data registers `vector_<dtype>` (`dtype` is a placeholder representing the data types supported by the C API, such as `half` and `float`) and mask registers `vector_bool`. For computation APIs, the function is to obtain data from a given register, perform computation, and store the result in a given register. For movement APIs, the function is to implement data movement between the UB and registers. Therefore, compared with the Memory vector computation C API, the Reg vector computation C API leaves the data movement and Reg computation process under your autonomous control, thereby achieving greater development freedom.

### How to Use the Reg Vector Computation API

The register-based programming model loads data from the UB into registers through Reg movement instructions (Reg data movement in), performs complex mathematical computation, and then moves the data out to the UB through Reg movement instructions (Reg data movement out). All computation logic is completed in registers, thereby reducing repeated reads and writes of intermediate data in the UB and greatly improving overall performance. The specific process is as follows:

**Figure 1** Reg vector computation

![](../../../figures/reg_vector_overview.png "Reg vector computation")

Taking the [Reg vector computation programming example](#reg-vector-computation-programming-example) as an example, the complete Vector Function computation process consists of the following parts:

- Write and call Vector Functions. These functions are marked with `__simd_vf__` and can be called within a kernel function.
- Define vector data registers `vector_<dtype>` and mask registers `vector_bool`. For more Reg data types, see [Reg Data Type Definition](../defs/type/data_type_definition.md).
- Write a loop to process data of multiple VL lengths. The [asc_update_mask](./reg_mask/asc_update_mask.md) series of APIs is used to update the mask participating in computation. Each loop consumes elements of one VL length.
- Within the loop, call the Reg data movement in API for continuous aligned move-in ([asc_loadalign](./load/asc_loadalign.md)) to move in data of a single VL length from the UB.
- Within the loop, call the Reg computation API [asc_add](./reg_arith/asc_add.md) to complete a single Repeat computation.
- Within the loop, call the Reg data movement out API for continuous aligned move-out ([asc_storealign](./store/asc_storealign.md)) to move the computed data out to the UB.

### Reg Vector Computation Programming Example

```cpp
constexpr uint32_t ELEMENT_COUNT = 64;

__simd_vf__ inline void add_vf(__ubuf__ float* dst, __ubuf__ float* src0, __ubuf__ float* src1)
{
    vector_float dst_reg;
    vector_float src0_reg;
    vector_float src1_reg;
    uint32_t count = ELEMENT_COUNT;
    vector_bool mask = asc_update_mask_b32(count);
    asc_loadalign(src0_reg, src0);
    asc_loadalign(src1_reg, src1);
    asc_add(dst_reg, src0_reg, src1_reg, mask);
    asc_storealign(dst, dst_reg, mask);
}

__global__ __vector__ void asc_add_kernel(__gm__ float* dst, __gm__ float* src0, __gm__ float* src1)
{
    asc_init();
    __ubuf__ float dst_local[ELEMENT_COUNT];
    __ubuf__ float src0_local[ELEMENT_COUNT];
    __ubuf__ float src1_local[ELEMENT_COUNT];

    // Move GM data to UB addresses src0_local and src1_local.
    asc_copy_gm2ub_align(src0_local, src0, ELEMENT_COUNT * sizeof(float));
    asc_copy_gm2ub_align(src1_local, src1, ELEMENT_COUNT * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);

    // Call the vf function.
    asc_vf_call<add_vf>(dst_local, src0_local, src1_local);

    // Move data at UB address dst_local to GM.
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(dst, dst_local, ELEMENT_COUNT * sizeof(float));
    asc_sync();
}
```

>[!NOTE] Note
>
>- Data movement between GM and UB must pass through the C API data movement API.
>- The pipeline type of a Vector Function is PIPE_V. If UB address overlap or cross-pipeline dependency exists inside a Vector Function, [asc_mem_bar](./reg_sync/asc_mem_bar.md) must be inserted based on the constraints of the specific API.

### Constraints

- Reg vector computation C APIs that output results through reference parameters return directly when called on a non-AIV.
- Reg vector computation C APIs that output results through function return values return the default-constructed value of the corresponding vector type when called on a non-AIV.
- Reg vector computation C APIs must be called within a Vector Function (a function marked with `__simd_vf__`). They do not support being called directly in an `__aicore__` function. For the call relationship, see [SIMD BuiltIn Keywords](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md).
- For Reg vector computation C APIs that support configuring the `mask` parameter, `mask` must be assigned in advance through the [mask setting API](./reg_mask/reg_mask.md) before being passed in. The content of an unassigned mask register is undefined, which may cause incorrect valid element positions.
- During Reg vector computation, if `mask` is not set properly and causes access to an invalid memory position, undefined behavior will occur.

## API

### VF Call

**Table 1** VF call APIs

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_vf_call](vf_call/asc_vf_call.md) | Starts a Vector Function (VF) subtask in the Kernel. Reg vector computation C APIs can be called within the VF function. | `utils/base/helpers.h` |

### Reg Data Movement In

The Reg data movement-in API is used to move data in Unified Buffer (UB) into a vector data register, mask register, or unaligned register. For the introduction of the specific API, see [Reg Data Movement In Overview](load/overview.md).

### Reg Gather Load

**Table 2** Reg gather load APIs

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_gather](ub_gather/asc_gather.md) | Gathers elements of source operand `src` into destination operand `dst` according to index position `index` (UB source gather mode). | `c_api/reg_compute/gather/ub_gather.h` |
| [asc_gather_datablock](ub_gather/asc_gather_datablock.md) | Given the base address and index of the source operand in the UB, gathers the source operand into the destination operand by DataBlock according to the index position. | `c_api/reg_compute/gather/ub_gather.h` |

### Reg Data Movement Out

The Reg data movement-out API is used to write data in a vector data register, mask register, or unaligned register into Unified Buffer (UB). For the introduction of the specific API, see [Reg Data Movement Out Overview](store/overview.md).

### Reg Scatter Store

**Table 3** Reg scatter store APIs

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_scatter](scatter/asc_scatter.md) | Scatters the elements of source operand `src` into destination operand `dst` according to index value `index`. | `c_api/reg_compute/scatter/ub_scatter.h` |

### Reg-to-Reg Movement

**Table 4** Reg-to-reg movement APIs

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_copy](reg_copy/asc_copy.md) | Completes data movement within a register. | `c_api/reg_compute/reg_copy.h` |
| [asc_extract_mask](reg_copy/asc_extract_mask.md) | Extracts a mask register from a vector data register and returns the result through the function return value. | `c_api/reg_compute/reg_copy.h` |
| [asc_mask](reg_copy/asc_mask.md) | Returns the mask copy result of a vector data register or mask register through the function return value. | `c_api/reg_compute/reg_copy.h` |

### Basic Arithmetic

The basic arithmetic APIs provide register-level element-wise arithmetic operations. For details about specific APIs, see [Basic Arithmetic Overview](reg_arith/overview.md).

### Logical Computation

The logical computation API provides register-level bitwise logic and shift operations. For the introduction of the specific API, see [Logical Computation Overview](reg_logic/overview.md).

### Reduction Computation

The reduction computation API provides register-level reduction operations. For the introduction of the specific API, see [Reduction Computation Overview](reg_reduce/overview.md).

### Gather Operation

**Table 5** Aggregation operation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_gather](reg_gather/asc_gather.md) | Gathers elements of source operand `src` into destination operand `dst` according to index position `index` (register source gather mode). | `c_api/reg_compute/compute/reg_gather.h` |

### Broadcast Operation

**Table 6** Broadcast operation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_duplicate](reg_broadcast/asc_duplicate.md) | Fills destination operand `dst` with the lowest-bit element of source operand `src` according to `mask`. | `c_api/reg_compute/compute/reg_broadcast.h` |
| [asc_duplicate_highest](reg_broadcast/asc_duplicate_highest.md) | Fills destination operand `dst` with the highest-bit element of source operand `src` according to `mask`. Elements in `dst` not filtered by `mask` are set to 0. | `c_api/reg_compute/compute/reg_broadcast.h` |
| [asc_duplicate_highest_merge](reg_broadcast/asc_duplicate_highest_merge.md) | Fills destination operand `dst` with the highest-bit element of source operand `src` according to `mask`. Elements in `dst` not filtered by `mask` preserve their original values. | `c_api/reg_compute/compute/reg_broadcast.h` |
| [asc_duplicate_merge](reg_broadcast/asc_duplicate_merge.md) | Fills destination operand `dst` with the lowest-bit element of source operand `src` according to `mask`. Elements in `dst` not filtered by `mask` preserve their original values. | `c_api/reg_compute/compute/reg_broadcast.h` |
| [asc_duplicate_scalar](reg_broadcast/asc_duplicate_scalar.md) | Fills destination operand `dst` with `value` according to `mask`. | `c_api/reg_compute/compute/reg_broadcast.h` |
| [asc_duplicate_scalar_merge](reg_broadcast/asc_duplicate_scalar_merge.md) | Fills destination operand `dst` with `value` according to `mask`. Elements in `dst` not filtered by `mask` preserve their original values. | `c_api/reg_compute/compute/reg_broadcast.h` |

### Compound Computation

The compound computation API provides register-level element-by-element compound operations. For the introduction of the specific API, see [Compound Computation Overview](reg_fused/overview.md).

### Comparison Computation

The comparison computation API provides register-level element-by-element comparison operations. For the introduction of the specific API, see [Comparison Computation Overview](reg_compare/overview.md).

### Layout Transformation

**Table 7** Layout transformation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_deintlv](reg_permute_sel/asc_deintlv.md) | Given source operands `src0` and `src1`, de-interleaves the elements of `src0` and `src1` into destination operands `dst0` and `dst1`. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_intlv](reg_permute_sel/asc_intlv.md) | Interleaves the elements of source operands `src0` and `src1` and stores them into destination operands `dst0` and `dst1`. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_pack_to_high](reg_permute_sel/asc_pack_to_high.md) | Selects the low 8 bits (b16), low 16 bits (b32), or low 32 bits (b64) of the elements in the source operand and writes them to the high half of the destination operand (when the data type is `vector_bool`, the low 1 bit of every 2 bits is selected). | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_pack_to_low](reg_permute_sel/asc_pack_to_low.md) | Selects the low 8 bits (b16), low 16 bits (b32), or low 32 bits (b64) of the elements in the source operand and writes them to the low half of the destination operand (when the data type is `vector_bool`, the low 1 bit of every 2 bits is selected). | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_select](reg_permute_sel/asc_select.md) | Selects elements from source operands `src0` and `src1` according to the bit values of `mask` to obtain destination operand `dst`. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_squeeze](reg_permute_sel/asc_squeeze.md) | Copies the valid elements in `src` selected by `mask` to `dst` in sequence. The valid elements are arranged contiguously from low to high, and the remaining positions are set to 0. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_squeeze_and_storeunalign](reg_permute_sel/asc_squeeze_and_storeunalign.md) | Reg computation data movement API, suitable for the scenario where valid elements are filtered from a vector data register and then moved out contiguously to the UB at a start address that is not 32B-aligned. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_squeeze_and_storeunalign_finalize](reg_permute_sel/asc_squeeze_and_storeunalign_finalize.md) | Reg computation data movement API, suitable for the tail block scenario where valid elements are filtered from a vector data register and then moved out contiguously to the UB at a start address that is not 32B-aligned. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_squeeze_and_storeunalign_init](reg_permute_sel/asc_squeeze_and_storeunalign_init.md) | Clears the AR special register. The AR register is used together with [asc_squeeze_and_storeunalign](reg_permute_sel/asc_squeeze_and_storeunalign.md) and [asc_squeeze_and_storeunalign_finalize](reg_permute_sel/asc_squeeze_and_storeunalign_finalize.md). | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_unpack](reg_permute_sel/asc_unpack.md) | Vector unpack operation. | `c_api/reg_compute/compute/reg_permute_sel.h` |
| [asc_unsqueeze](reg_permute_sel/asc_unsqueeze.md) | Performs decompression according to `mask` and outputs the generated data to `dst`. | `c_api/reg_compute/compute/reg_permute_sel.h` |

### Index Operations

**Table 8** Index operation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_arange](reg_index/asc_arange.md) | Generates an increasing/decreasing index starting from the passed-in `value`, and stores the generated index in `dst`. | `c_api/reg_compute/compute/reg_index.h` |

### Histogram

**Table 9** Histogram API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_cumulative_histogram](reg_histogram/asc_cumulative_histogram.md) | Performs cumulative statistics on histogram data. | `c_api/reg_compute/compute/reg_histogram.h` |
| [asc_frequency_histogram](reg_histogram/asc_frequency_histogram.md) | Performs frequency statistics on histogram data. | `c_api/reg_compute/compute/reg_histogram.h` |

### Mask Register Operation

**Table 10** Mask register operation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_create_mask](reg_mask/asc_create_mask.md) | Generates the corresponding mask register according to the input parameter. | `c_api/reg_compute/compute/reg_mask.h` |
| [asc_get_mask_spr](reg_mask/asc_get_mask_spr.md) | Reads the `mask` value from the special register SPR{MASK1, MASK0} and returns the corresponding `mask` data according to the data type format. Both MASK0 and MASK1 are 64-bit registers. | `c_api/reg_compute/compute/reg_mask.h` |
| [asc_update_mask](reg_mask/asc_update_mask.md) | Generates the value in the corresponding mask register according to the size of `value`. | `c_api/reg_compute/compute/reg_mask.h` |

### Address Register Operation

**Table 11** Address register operation API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_update_addr_reg](reg_addr_reg/asc_update_addr_reg.md) | The address register is initialized through this API, and then used in a loop to store address offsets. | `c_api/reg_compute/compute/reg_addr_reg.h` |

### Type Conversion

**Table 12** Type conversion API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_bfloat162e1m2x2](reg_convert/asc_bfloat162e1m2x2.md) | Converts the `bfloat16_t` type to the `fp4x2_e1m2_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_bfloat162e2m1x2](reg_convert/asc_bfloat162e2m1x2.md) | Converts the `bfloat16_t` type to the `fp4x2_e2m1_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_bfloat162float](reg_convert/asc_bfloat162float.md) | Converts the `bfloat16_t` type to the `float` type, with no rounding mode. | `c_api/reg_compute/reg_convert.h` |
| [asc_bfloat162half](reg_convert/asc_bfloat162half.md) | Converts the `bfloat16_t` type to the `half` type, and supports multiple rounding modes and saturation/non-saturation modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_bfloat162int32](reg_convert/asc_bfloat162int32.md) | Converts `bfloat16_t` type data to the `int32_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_cast](reg_convert/asc_cast.md) | General register type conversion API that supports selecting the rounding mode, saturation mode, and data position through compile-time tags. | `c_api/reg_compute/reg_convert.h` |
| [asc_ceil](reg_convert/asc_ceil.md) | Rounds the floating-point elements in the source operand to integer values in CEIL mode (rounding toward positive infinity), with the result retaining the original floating-point data type. | `c_api/reg_compute/reg_convert.h` |
| [asc_e1m2x22bfloat16](reg_convert/asc_e1m2x22bfloat16.md) | Converts the `fp4x2_e1m2_t` type to the `bfloat16_t` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_e2m1x22bfloat16](reg_convert/asc_e2m1x22bfloat16.md) | Converts the `fp4x2_e2m1_t` type to the `bfloat16_t` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_e4m32float](reg_convert/asc_e4m32float.md) | Converts the `fp8_e4m3fn_t` type to the `float` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_e5m22float](reg_convert/asc_e5m22float.md) | Converts the `fp8_e5m2_t` type to the `float` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2bfloat16](reg_convert/asc_float2bfloat16.md) | Converts the `float` type to the `bfloat16_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2e4m3](reg_convert/asc_float2e4m3.md) | Converts the `float` type to the `fp8_e4m3fn_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2e5m2](reg_convert/asc_float2e5m2.md) | Converts the `float` type to the `fp8_e5m2_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2half](reg_convert/asc_float2half.md) | Converts the `float` type to the `half` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2hif8](reg_convert/asc_float2hif8.md) | Converts the `float` type to the `hifloat8_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2int16](reg_convert/asc_float2int16.md) | Converts the `float` type to the `int16_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2int32](reg_convert/asc_float2int32.md) | Converts the `float` type to the `int32_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_float2int64](reg_convert/asc_float2int64.md) | Converts the `float` type to the `int64_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_floor](reg_convert/asc_floor.md) | Rounds the floating-point elements in the source operand to integer values in FLOOR mode (rounding toward negative infinity), with the result retaining the original floating-point data type. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2bfloat16](reg_convert/asc_half2bfloat16.md) | Converts `half` type data to the `bfloat16_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2float](reg_convert/asc_half2float.md) | Converts `half` type data to the `float` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2hif8](reg_convert/asc_half2hif8.md) | Converts the `half` type to the `hifloat8_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2int16](reg_convert/asc_half2int16.md) | Converts `half` type data to the `int16_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2int32](reg_convert/asc_half2int32.md) | Converts `half` type data to the `int32_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2int4x2](reg_convert/asc_half2int4x2.md) | Converts the `half` type to the `int4x2_t` type, and supports multiple rounding modes and saturation/non-saturation modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2int8](reg_convert/asc_half2int8.md) | Converts the `half` type to the `int8_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_half2uint8](reg_convert/asc_half2uint8.md) | Converts the `half` type to the `uint8_t` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_hif82float](reg_convert/asc_hif82float.md) | Converts the `hifloat8_t` type to the `float` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_hif82half](reg_convert/asc_hif82half.md) | Converts `hifloat8_t` type data to the `half` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int162float](reg_convert/asc_int162float.md) | Converts the `int16_t` type to the `float` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int162half](reg_convert/asc_int162half.md) | Converts the `int16_t` type to the `half` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int162int32](reg_convert/asc_int162int32.md) | Converts the `int16_t` type to the `int32_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int162uint32](reg_convert/asc_int162uint32.md) | Converts the `int16_t` type to the `uint32_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int162uint8](reg_convert/asc_int162uint8.md) | Converts the `int16_t` type to the `uint8_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int322float](reg_convert/asc_int322float.md) | Converts the `int32_t` type to the `float` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_int322int16](reg_convert/asc_int322int16.md) | Converts the `int32_t` type to the `int16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int322int64](reg_convert/asc_int322int64.md) | Converts the `int32_t` type to the `int64_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int322uint16](reg_convert/asc_int322uint16.md) | Converts the `int32_t` type to the `uint16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int322uint8](reg_convert/asc_int322uint8.md) | Converts the `int32_t` type to the `uint8_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_int4x22bfloat16](reg_convert/asc_int4x22bfloat16.md) | Converts the `int4x2_t` type to the `bfloat16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int4x22half](reg_convert/asc_int4x22half.md) | Converts the `int4x2_t` type to the `half` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int4x22int16](reg_convert/asc_int4x22int16.md) | Converts the `int4x2_t` type to the `int16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int642float](reg_convert/asc_int642float.md) | Converts `int64_t` type data to the `float` type, and supports multiple rounding modes. | `c_api/reg_compute/reg_convert.h` |
| [asc_int642int32](reg_convert/asc_int642int32.md) | Converts the `int64_t` type to the `int32_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int82half](reg_convert/asc_int82half.md) | Converts the `int8_t` type to the `half` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int82int16](reg_convert/asc_int82int16.md) | Converts the `int8_t` type to the `int16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_int82int32](reg_convert/asc_int82int32.md) | Converts the `int8_t` type to the `int32_t` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |
| [asc_rint](reg_convert/asc_rint.md) | Rounds the floating-point elements in the source operand to integer values in RINT mode (round half to even), with the result retaining the original floating-point data type. | `c_api/reg_compute/reg_convert.h` |
| [asc_round](reg_convert/asc_round.md) | Rounds the floating-point elements in the source operand to integer values in ROUND mode (round half away from zero), with the result retaining the original floating-point data type. | `c_api/reg_compute/reg_convert.h` |
| [asc_trunc](reg_convert/asc_trunc.md) | Truncates the floating-point elements in the source operand to integer values in TRUNC mode (truncation toward zero), with the result retaining the original floating-point data type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint162uint32](reg_convert/asc_uint162uint32.md) | Converts the `uint16_t` type to the `uint32_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint162uint8](reg_convert/asc_uint162uint8.md) | Converts the `uint16_t` type to the `uint8_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint322int16](reg_convert/asc_uint322int16.md) | Converts the `uint32_t` type to the `int16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint322uint16](reg_convert/asc_uint322uint16.md) | Converts the `uint32_t` type to the `uint16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint322uint8](reg_convert/asc_uint322uint8.md) | Converts the `uint32_t` type to the `uint8_t` type, and supports specifying the write position of the conversion result. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint82half](reg_convert/asc_uint82half.md) | Converts the `uint8_t` type to the `half` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint82uint16](reg_convert/asc_uint82uint16.md) | Converts the `uint8_t` type to the `uint16_t` type. | `c_api/reg_compute/reg_convert.h` |
| [asc_uint82uint32](reg_convert/asc_uint82uint32.md) | Converts the `uint8_t` type to the `uint32_t` type, and supports specifying the read position of the source data. | `c_api/reg_compute/reg_convert.h` |

### Synchronization Control

**Table 13** Synchronization control API

| API Name | Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_mem_bar](reg_sync/asc_mem_bar.md) | Synchronization instruction between different pipelines within a Reg compute macro function. | `c_api/reg_compute/reg_sync.h` |
