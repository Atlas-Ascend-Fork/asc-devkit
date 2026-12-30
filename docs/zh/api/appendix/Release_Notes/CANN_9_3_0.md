# C API

本文介绍CANN 9.3.0在3510架构上的C API新增重载、接口变更和废弃接口。

## 一、新增接口与重载

### 1、include/c_api/cache_ctrl/cache_ctrl.h

本节列出缓存控制接口新增的3510接口原型。

| 接口 | 接口原型 |
| --- | --- |
| [`asc_dcci_entire_ub`](../../SIMD-API/c_api/cache_ctrl/asc_dcci.md) | `__aicore__ inline void asc_dcci_entire_ub()` |

### 2、include/c_api/cube_datamove/cube_datamove.h

本节列出4个矩阵搬运接口新增支持的FP8数据类型。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_copy_gm2l1`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1.md) | `fp8_e8m0_t` |
| [`asc_copy_gm2l1_align`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) |`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`|
| [`asc_copy_gm2l1_dn2nz`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) | `fp8_e8m0_t` |
| [`asc_copy_gm2l1_nd2nz`](../../SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz.md) | `fp8_e8m0_t` |

### 3、include/c_api/experimental/loadalign_exp.h

本节中的试验接口需要启用`CANN_ASC_USE_EXPERIMENTAL`，下表列出解交织搬入接口新增支持的数据类型；接口稳定性和使用约束见各头文件。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_loadalign_deintlv`](../../SIMD-API/c_api/experimental/asc_loadalign_deintlv.md) |`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`|

### 4、include/c_api/experimental/reg_arith_exp.h

本节列出3个试验算术接口新增支持的数据类型。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_add_carry`](../../SIMD-API/c_api/experimental/asc_add_carry.md) |`int32_t`、`uint32_t`|
| [`asc_mull`](../../SIMD-API/c_api/experimental/asc_mull.md) |`int32_t`、`uint32_t`|
| [`asc_sub_carry`](../../SIMD-API/c_api/experimental/asc_sub_carry.md) |`int32_t`、`uint32_t`|

### 5、include/c_api/experimental/reg_permute_sel_exp.h

本节列出试验排列接口新增支持的数据类型。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_deintlv`](../../SIMD-API/c_api/experimental/asc_deintlv.md) |`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`|
| [`asc_intlv`](../../SIMD-API/c_api/experimental/asc_intlv.md) |`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`|
| [`asc_deintlv_b16`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_deintlv_b32`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_deintlv_b8`](../../SIMD-API/c_api/experimental/asc_deintlv.md) | `bool` |
| [`asc_intlv_b16`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |
| [`asc_intlv_b32`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |
| [`asc_intlv_b8`](../../SIMD-API/c_api/experimental/asc_intlv.md) | `bool` |

### 6、include/c_api/reg_compute/compute/reg_fused.h

本节列出融合计算接口新增的源类型和目标类型组合。

| 接口 | src | dst |
| --- | --- | --- |
| [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) | `float` | `half` |

### 7、include/c_api/reg_compute/reg_convert.h

本节列出类型转换接口新增的源类型和目标类型组合。

`src`和`dst`分别表示源类型和目标类型，例如`src`为`float`、`dst`为`bfloat16_t`。舍入、饱和及位置配置见接口文档。

| 接口 | src | dst |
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

### 8、include/c_api/reg_compute/scatter/ub_scatter.h

本节列出离散搬出接口新增的类型组合。

| 接口 | dst | src | index |
| --- | --- | --- | --- |
| [`asc_scatter`](../../SIMD-API/c_api/reg_compute/scatter/asc_scatter.md) | `fp8_e8m0_t` | `fp8_e8m0_t` | `uint16_t` |

### 9、include/c_api/reg_compute/store/storealign.h

本节列出对齐搬出接口新增支持的数据类型。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_storealign_1st_postupdate`](../../SIMD-API/c_api/reg_compute/store/asc_storealign_1st_postupdate.md) | `fp8_e8m0_t` |
| [`asc_storealign_intlv`](../../SIMD-API/c_api/reg_compute/store/asc_storealign_intlv.md) | `float` |

### 10、include/c_api/vector_compute/compute/vector_sort.h

本节列出排序辅助接口新增的接口原型。

| 接口 | 接口原型 |
| --- | --- |
| [`asc_get_vms4_sr`](../../SIMD-API/c_api/vector_compute/vector_sort/asc_get_vms4_sr.md) | `__aicore__ inline void asc_get_vms4_sr(uint16_t sorted_num[4])` |

### 11、include/c_api/vector_datamove/vector_datamove.h

本节列出数据搬运接口新增支持的数据类型。

| 接口 | 数据类型 |
| --- | --- |
| [`asc_copy_gm2ub_align`](../../SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align.md) | `fp8_e8m0_t` |
| [`asc_copy_ub2gm_align`](../../SIMD-API/c_api/vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align.md) | `fp8_e8m0_t` |
| [`asc_set_copy_pad_val`](../../SIMD-API/c_api/vector_datamove/asc_set_copy_pad_val.md) |`int64_t`、`uint64_t`|

## 二、接口变更

### 1、include/c_api/vector_datamove/vector_datamove.h

本节列出连续搬运接口的参数类型变更及变更后的接口原型。

- `asc_copy_gm2ub`和`asc_copy_ub2gm`的`burst_count`、`burst_len`参数由`uint16_t`扩宽为`uint32_t`。
- `asc_copy_gm2ub`的`src_stride`和`asc_copy_ub2gm`的`dst_stride`由`uint16_t`扩宽为`uint64_t`。
- `asc_copy_gm2ub`的`dst_stride`和`asc_copy_ub2gm`的`src_stride`由`uint16_t`扩宽为`uint32_t`。

| 接口 | 接口原型 |
| --- | --- |
| [`asc_copy_gm2ub`](../../SIMD-API/c_api/vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) | `__aicore__ inline void asc_copy_gm2ub(__ubuf__ void* dst, __gm__ void* src, uint32_t burst_count, uint32_t burst_len, uint64_t src_stride, uint32_t dst_stride)` |
| [`asc_copy_ub2gm`](../../SIMD-API/c_api/vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510_9201.md) | `__aicore__ inline void asc_copy_ub2gm(__gm__ void* dst, __ubuf__ void* src, uint32_t burst_count, uint32_t burst_len, uint64_t dst_stride, uint32_t src_stride)` |

## 三、接口废弃

`asc_mul_scalar_float2half_rn`的4个重载计划于2027年11月2日移除，请改用 [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md)。

### 1、include/c_api/reg_compute/compute/reg_fused.h

本节列出融合计算接口的废弃范围及替代接口。

| 接口 | src | dst | 替代接口 |
| --- | --- | --- | --- |
| [`asc_mul_scalar_float2half_rn`](../../SIMD-API/c_api/deprecated_interface/asc_mul_scalar_float2half_rn_deprecated.md) | `float` | `half` | [`asc_mul_scalar_float2half_rna`](../../SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) |
