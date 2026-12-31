# C API

<!-- md-trans-meta sourceCommit=eade10dc3d5731fc26d1226d667052ce1b7eb11d translatedAt=2026-12-28T12:11:23.468Z pushedAt=2026-12-29T08:12:45.879Z nl=2 -->

This document describes the C API additions and overloads, API changes, and deprecated APIs in CANN 9.3.0 on the 3510 architecture.

## 1. API Additions and Overloads

### 1. include/c_api/cache_ctrl/cache_ctrl.h

This section lists the 3510 API prototypes added to the cache control APIs.

| API | API Prototype |
| --- | --- |
| [`asc_dcci_entire_ub`](../../SIMD-API/c_api/cache_ctrl/asc_dcci.md) | `__aicore__ inline void asc_dcci_entire_ub()` |

### 2. include/c_api/cube_datamove/cube_datamove.h

This section lists the FP8 data types supported by the additions to four matrix copy APIs.

| API | Data Type |
| --- | --- |
| [`asc_copy_gm2l1`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1.md) | `fp8_e8m0_t` |
| [`asc_copy_gm2l1_align`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) |`fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`|
| [`asc_copy_gm2l1_dn2nz`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) | `fp8_e8m0_t` |
| [`asc_copy_gm2l1_nd2nz`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz.md) | `fp8_e8m0_t` |

### 3. include/c_api/experimental/loadalign_exp.h

The experimental APIs in this section require `CANN_ASC_USE_EXPERIMENTAL` to be enabled. The following table lists the data types supported by the deinterleaving load-in API additions. For API stability and usage constraints, see the respective header files.

| API | Data Type |
| --- | --- |
| [`asc_loadalign_deintlv`](../../SIMD-API/c_api/experimental/asc_loadalign_deintlv.md) |`bfloat16_t`, `float`, `fp4x2_e1m2_t`, `fp4x2_e2m1_t`, `fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`, `half`, `hifloat8_t`, `int16_t`, `int32_t`, `int4b_t`, `int8_t`, `uint16_t`, `uint32_t`, `uint8_t`|

### 4. include/c_api/experimental/reg_arith_exp.h

This section lists the data types supported by the additions to three experimental arithmetic APIs.

| API | Data Type |
| --- | --- |
| [`asc_add_carry`](../../SIMD-API/c_api/experimental/asc_add_carry.md) |`int32_t`, `uint32_t`|
| [`asc_mull`](../../SIMD-API/c_api/experimental/asc_mull.md) |`int32_t`, `uint32_t`|
| [`asc_sub_carry`](../../SIMD-API/c_api/experimental/asc_sub_carry.md) |`int32_t`, `uint32_t`|

### 5. include/c_api/experimental/reg_permute_sel_exp.h

This section lists the data types supported by the additions to the experimental permutation APIs.

| API | Data Type |
| --- | --- |
| [`asc_deintlv`](../../SIMD-API/c_api/experimental/asc_deintlv.md) |`bfloat16_t`, `float`, `fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`, `half`, `hifloat8_t`, `int16_t`, `int32_t`, `int8_t`, `uint16_t`, `uint32_t`, `uint8_t`|
| [`asc_intlv`](../../SIMD-API/c_api/experimental/asc_intlv.md) |`bfloat16_t`, `float`, `fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`, `half`, `hifloat8_t`, `int16_t`, `int32_t`, `int8_t`, `uint16_t`, `uint32_t`, `uint8_t`|
| [`asc_deintlv_b16`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_deintlv_b32`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_deintlv_b8`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_intlv_b16`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |
| [`asc_intlv_b32`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |
| [`asc_intlv_b8`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |

### 6. include/c_api/reg_compute/compute/reg_fused.h

This section lists the source type and target type combinations added to the fusion computation APIs.

| API | src | dst |
| --- | --- | --- |
| [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) | `float` | `half` |

### 7. include/c_api/reg_compute/reg_convert.h

This section lists the source type and target type combinations added to the type conversion APIs.

`src` and `dst` represent the source type and target type, respectively. For example, `src` is `float` and `dst` is `bfloat16_t`. For rounding, saturation, and position configuration, see the API documentation.

| API | src | dst |
| --- | --- | --- |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `bfloat16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `fp4x2_e1m2_t` | `bfloat16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `fp4x2_e2m1_t` | `bfloat16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `bfloat16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int4x2_t` | `bfloat16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `bfloat16_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `fp8_e4m3fn_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `fp8_e5m2_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `hifloat8_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int16_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int32_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int64_t` | `float` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `bfloat16_t` | `fp4x2_e1m2_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `bfloat16_t` | `fp4x2_e2m1_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `fp8_e4m3fn_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `fp8_e5m2_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `bfloat16_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `hifloat8_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int16_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int4x2_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int8_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint8_t` | `half` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `hifloat8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `hifloat8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int32_t` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int4x2_t` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int8_t` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint32_t` | `int16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `bfloat16_t` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int16_t` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int64_t` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int8_t` | `int32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `int4x2_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `float` | `int64_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int32_t` | `int64_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `int8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int32_t` | `uint16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint32_t` | `uint16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint8_t` | `uint16_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int16_t` | `uint32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint16_t` | `uint32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint8_t` | `uint32_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `half` | `uint8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int16_t` | `uint8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `int32_t` | `uint8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint16_t` | `uint8_t` |
| [`asc_cast`](../../SIMD-API/c_api/reg_compute/reg_convert/asc_cast.md) | `uint32_t` | `uint8_t` |

### 8. include/c_api/reg_compute/scatter/ub_scatter.h

This section lists the type combinations added to the scatter copy-out APIs.

| API | dst | src | index |
| --- | --- | --- | --- |
| [`asc_scatter`](../../SIMD-API/c_api/reg_compute/scatter/asc_scatter.md) | `fp8_e8m0_t` | `fp8_e8m0_t` | `uint16_t` |

### 9. include/c_api/reg_compute/store/storealign.h

This section lists the data types supported by the additions to the aligned copy-out APIs.

| API | Data Type |
| --- | --- |
| [`asc_storealign_1st_postupdate`](../../SIMD-API/c_api/reg_compute/store/asc_storealign_1st_postupdate.md) | `fp8_e8m0_t` |
| [`asc_storealign_intlv`](../../SIMD-API/c_api/reg_compute/store/asc_storealign_intlv.md) | `float` |

### 10. include/c_api/vector_compute/compute/vector_sort.h

This section lists the API prototypes added to the sort auxiliary APIs.

| API | API Prototype |
| --- | --- |
| [`asc_get_vms4_sr`](../../SIMD-API/c_api/vector_compute/vector_sort/asc_get_vms4_sr.md) | `__aicore__ inline void asc_get_vms4_sr(uint16_t sorted_num[4])` |

### 11. include/c_api/vector_datamove/vector_datamove.h

This section lists the data types supported by the additions to the data copy APIs.

| API | Data Type |
| --- | --- |
| [`asc_copy_gm2ub_align`](../../SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align.md) | `fp8_e8m0_t` |
| [`asc_copy_ub2gm_align`](../../SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align.md) | `fp8_e8m0_t` |
| [`asc_set_copy_pad_val`](../../SIMD-API/c_api/vector_datamove/asc_set_copy_pad_val.md) |`int64_t`, `uint64_t`|

## 2. API Changes

### 1. include/c_api/vector_datamove/vector_datamove.h

This section lists the parameter type changes of the continuous copy APIs and the API prototypes after the changes.

- The `burst_count` and `burst_len` parameters of `asc_copy_gm2ub` and `asc_copy_ub2gm` are expanded from `uint16_t` to `uint32_t`.
- The `src_stride` of `asc_copy_gm2ub` and the `dst_stride` of `asc_copy_ub2gm` are expanded from `uint16_t` to `uint64_t`.
- The `dst_stride` of `asc_copy_gm2ub` and the `src_stride` of `asc_copy_ub2gm` are expanded from `uint16_t` to `uint32_t`.

| API | API Prototype |
| --- | --- |
| [`asc_copy_gm2ub`](../../SIMD-API/c_api/vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) | `__aicore__ inline void asc_copy_gm2ub(__ubuf__ void* dst, __gm__ void* src, uint32_t burst_count, uint32_t burst_len, uint64_t src_stride, uint32_t dst_stride)` |
| [`asc_copy_ub2gm`](../../SIMD-API/c_api/vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) | `__aicore__ inline void asc_copy_ub2gm(__gm__ void* dst, __ubuf__ void* src, uint32_t burst_count, uint32_t burst_len, uint64_t dst_stride, uint32_t src_stride)` |

## 3. Deprecated APIs

The four overloads of `asc_mul_scalar_float2half_rn` are scheduled to be removed on November 2, 2027. Use [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) instead.

### 1. include/c_api/reg_compute/compute/reg_fused.h

This section lists the deprecation scope and replacement APIs of the fusion computation APIs.

| API | src | dst | Replacement API |
| --- | --- | --- | --- |
| [`asc_mul_scalar_float2half_rn`](../../SIMD-API/c_api/deprecated_interface/asc_mul_scalar_float2half_rn_deprecated.md) | `float` | `half` | [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) |
