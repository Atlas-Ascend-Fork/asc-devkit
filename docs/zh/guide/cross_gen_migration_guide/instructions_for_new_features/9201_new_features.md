# 9201新特性使用说明

本文介绍[NPU架构版本9201](../../programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)新增特性，为开发者将算子程序从其他架构迁移至9201架构提供参考。有关9201架构的整体变更，请参见[3510到9201架构变更](../9201_arch_migration/3510_to_9201_arch_changes.md)。

## 特性总览

**表 1**  9201新特性总览<a name="table_9201_new_feature_overview"></a>

| 分类 | 特性 | 相关基础API | 相关C API |
| - | - | - | - |
| 数据搬运 | [新增GM与UB间的Gather/Scatter数据搬运](#section_gather_scatter) | [GatherDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/GatherDataCopy.md)、[ScatterDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/ScatterDataCopy.md) | - |
| 数据搬运 | [GM到UB搬运接口新增Pre-Allocation能力](#section_pre_allocation) | [DataCopy（GM与UB连续数据搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMAndUB_continuous.md)等 | [asc_copy_gm2ub](../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_9201.md)、[asc_copy_gm2ub_align](../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_9201.md)、[asc_ndim_copy_gm2ub](../../../api/SIMD-API/c_api/vector_datamove/asc_ndim_copy_gm2ub/asc_ndim_copy_gm2ub_arch_9201.md) |
| 数据搬运 | [新增Remote Sync Write（RSW，远程同步写）与4K大包搬运](#section_remote_data_copy) | [RemoteDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/RemoteDataCopy.md) | [asc_remote_copy_ub2gm](../../../api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm.md)、[asc_remote_copy_ub2gm_align](../../../api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm_align.md) |
| 数据搬运 | [新增L2 Cache预取GM数据](#section_prefetch) | [Prefetch](../../../api/SIMD-API/basic_api/cache_control/Prefetch.md)、[PrefetchStop](../../../api/SIMD-API/basic_api/cache_control/PrefetchStop.md) | [asc_prefetch_gm2l2cache](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache.md)、[asc_prefetch_gm2l2cache_nd2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache_nd2nz.md)、[asc_prefetch_gm2l2cache_dn2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache_dn2nz.md)、[asc_prefetch_stop](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_stop.md) |
| 矩阵计算 | [Mmad新增混合精度与低比特输入类型](#section_mmad_types) | [Mmad](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/Mmad.md) | [asc_mmad](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md) |
| 矩阵计算 | [MmadMx新增MX输入类型](#section_mmad_types) | [MmadMx](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md) | [asc_mmad_mx](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad_mx_arch_9201.md) |
| 矢量计算 | [新增复合计算微指令](#section_fused_micro_op) | [FusedMulSubDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedMulSubDst.md)、[FusedNegMulAddDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedNegMulAddDst.md)、[FusedNegMulSubDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedNegMulSubDst.md) 等 | [asc_fma](../../../api/SIMD-API/c_api/reg_compute/reg_fused/asc_fma.md)、[asc_fms](../../../api/SIMD-API/c_api/reg_compute/reg_fused/asc_fms.md)、[asc_fnma](../../../api/SIMD-API/c_api/reg_compute/reg_fused/asc_fnma.md)、[asc_fnms](../../../api/SIMD-API/c_api/reg_compute/reg_fused/asc_fnms.md) |
| 矢量计算 | [交织/解交织新增单输出接口](#section_interleave_v2) | [Interleave](../../../api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/Interleave.md)、[DeInterleave](../../../api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/DeInterleave.md) | [asc_intlv](../../../api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_intlv.md)、[asc_deintlv](../../../api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_deintlv.md) |
| 矢量计算 | [Cast新增FP8相关转换通路](#section_cast_ext) | [Cast](../../../api/SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md)、[ReciprocalCast](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ReciprocalCast.md) | [asc_half2e4m3_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2e4m3_rn.md)、[asc_rcpe6m22bfloat16](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_rcpe6m22bfloat16.md)等 |
| 矢量计算 | [ExpSub新增(half, half)数据类型](#section_expsub) | [ExpSub](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ExpSub.md) | - |
| 矢量计算 | [新增PackDataBlock](#section_pack_data_block) | [PackDataBlock](../../../api/SIMD-API/basic_api/reg_vector_compute/data_compression/PackDataBlock.md) | [asc_pack_datablock](../../../api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_pack_datablock.md) |
| 矢量计算 | [Gather索引新增int4x2_t数据类型](#section_gather_int4x2) | [Gather](../../../api/SIMD-API/basic_api/reg_vector_compute/scatter_operations/Gather.md) | [asc_gather](../../../api/SIMD-API/c_api/reg_compute/reg_gather/asc_gather.md) |
| 矢量计算 | [双操作数MergingMode硬件化](#section_merging_mode) | [Add](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Add.md)、[Max](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Max.md)、[Min](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Min.md)、[Cast](../../../api/SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md)（部分通路） | [asc_add](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md)、[asc_max](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_max.md)、[asc_min](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_min.md)、[asc_half2int4x2](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2int4x2.md)等 |
| 头开销优化 | [Early Start能力硬件化](#section_early_start) | [WaitPreTaskEnd](../../../api/SIMD-API/basic_api/sync_control/inter_task_sync/WaitPreTaskEnd.md) | - |
| 缓存 | [ICache预加载粒度可配置](#section_icache_preload) | [ICachePreLoad（ISASI）](../../../api/SIMD-API/basic_api/cache_control/ICachePreLoad_ISASI.md) | [asc_icache_preload](../../../api/SIMD-API/c_api/cache_ctrl/asc_icache_preload.md) |
| 缓存 | [新增多CacheLine数据预加载](#section_multi_cacheline_preload) | [MultiDataCachelinePreload](../../../api/SIMD-API/basic_api/cache_control/MultiDataCachelinePreload.md) | [asc_multi_datacache_preload](../../../api/SIMD-API/c_api/cache_ctrl/asc_multi_datacache_preload.md) |
| 内存管理 | [新增LocalMemPool内存池管理](#section_local_mem_pool) | [LocalMemPool](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/LocalMemPool_intro.md) | - |
| 同步控制 | [新增分组同步](#section_group_sync) | [GroupSync](../../../api/SIMD-API/basic_api/sync_control/group_sync/group_sync.md)、[Sync](../../../api/SIMD-API/basic_api/sync_control/group_sync/Sync.md)、[Wait](../../../api/SIMD-API/basic_api/sync_control/group_sync/Wait.md)、[WaitAndClear](../../../api/SIMD-API/basic_api/sync_control/group_sync/WaitAndClear.md)、[Arrive](../../../api/SIMD-API/basic_api/sync_control/group_sync/Arrive.md)、[Init](../../../api/SIMD-API/basic_api/sync_control/group_sync/Init.md) | - |

## 特性说明

### 新增GM与UB间的Gather/Scatter数据搬运<a name="section_gather_scatter"></a>

#### 特性应用场景说明

9201架构新增Gather/Scatter接口在GM与UB之间进行数据离散搬运。

#### 功能说明

- [GatherDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/GatherDataCopy.md)：将GM中的数据聚集写入UB。目的端支持两种填充模式。Normal填充模式下数据块间允许间隔，dstStride须32B对齐且不小于burstLen；Compact填充模式下数据块紧凑排列，dstStride等于burstLen。支持通过GatherPadParams配置Padding填充（取数据块首元素填充或常量填充）。
- [ScatterDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/ScatterDataCopy.md)：将UB中的数据离散写入GM，通过offset张量描述各数据块在GM侧的目的地址偏移。源端同样支持Normal/Compact两种填充模式。

### 搬运接口新增Pre-Allocation能力<a name="section_pre_allocation"></a>

#### 特性应用场景说明

MTE2（GM到片上存储）搬运指令新增Pre-Allocation（预分配）能力，允许硬件提前从GM中把数据读到临时缓存中，减少内存访问的延迟。对应地，GM到UB方向的基础API搬运接口新增可选参数enablePreReadIgnoreSync，用于开启该能力，默认不开启。

#### 功能说明

可参考以下资料：

- 基础API：[DataCopy（GM与UB连续数据搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMAndUB_continuous.md)、[DataCopy（GM与UB高维切分数据搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMAndUB_highdim_split.md)、[DataCopy（GM与UB切片数据搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMAndUB_slice.md)、[DataCopy（GMToUB随路转换ND2NZ搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMToUB_ND2NZ.md)、[DataCopy（GMToUB多维数据搬运NDDMA）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMToUB_NDDMA.md)、[DataCopyPad（GMToUB非对齐数据搬运）](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_GMToUB.md)。
- C API：[asc_copy_gm2ub](../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_9201.md)、[asc_copy_gm2ub_align](../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_9201.md)、[asc_ndim_copy_gm2ub](../../../api/SIMD-API/c_api/vector_datamove/asc_ndim_copy_gm2ub/asc_ndim_copy_gm2ub_arch_9201.md)。

### 新增RSW与4K大包搬运<a name="section_remote_data_copy"></a>

#### 特性应用场景说明

9201架构新增[RemoteDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/RemoteDataCopy.md)接口，提供UB（Local Memory）到GM的搬运通路，并可启用Remote Sync Write（RSW，远程同步写）与4K大包搬运能力优化该类场景。

#### 功能说明

可参考以下资料：

- 基础API：[RemoteDataCopy](../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/RemoteDataCopy.md)。
- C API：[asc_remote_copy_ub2gm](../../../api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm.md)、[asc_remote_copy_ub2gm_align](../../../api/SIMD-API/c_api/vector_datamove/asc_remote_copy_ub2gm_align.md)。

### 新增L2 Cache预取<a name="section_prefetch"></a>

#### 特性应用场景说明

9201架构新增L2 Cache预取能力：通过[Prefetch](../../../api/SIMD-API/basic_api/cache_control/Prefetch.md)接口将后续要访问的GM数据提前预取到L2 Cache（仅预取到L2 Cache，不写入L1或UB目的侧），后续对同一GM地址的搬运可命中L2 Cache，降低访问延迟。

#### 功能说明

可参考以下资料：

- 基础API：[Prefetch](../../../api/SIMD-API/basic_api/cache_control/Prefetch.md)、[PrefetchStop](../../../api/SIMD-API/basic_api/cache_control/PrefetchStop.md)。
- C API：[asc_prefetch_gm2l2cache](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache.md)、[asc_prefetch_gm2l2cache_nd2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache_nd2nz.md)、[asc_prefetch_gm2l2cache_dn2nz](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_gm2l2cache_dn2nz.md)、[asc_prefetch_stop](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_prefetch_stop.md)。

### 矩阵计算新增输入类型<a name="section_mmad_types"></a>

#### 特性应用场景说明

3510架构的[Mmad](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/Mmad.md)仅支持左右矩阵同精度或fp8组合的类型，混合精度场景需要先反量化再计算。9201架构为Mmad与[MmadMx](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md)（MX格式矩阵乘）新增多种输入类型组合。

#### 功能说明

[Mmad](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/Mmad.md)新增的精度类型组合见下表。

**表 2**  Mmad新增精度类型组合

| 左矩阵类型 | 右矩阵类型 | 结果矩阵类型 |
| --- | --- | --- |
| half | int8_t | float |
| half | fp8_e4m3fn_t | float |
| half | int4x2_t | float |
| bfloat16_t | int8_t | float |
| bfloat16_t | fp8_e4m3fn_t | float |
| bfloat16_t | int4x2_t | float |
| int8_t | int4x2_t | int32_t |

[MmadMx](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md)新增的精度类型组合见下表。

**表 3**  MmadMx新增精度类型组合

| 左矩阵类型 | 右矩阵类型 |
| --- | --- |
| half | fp4x2_e2m1_t |
| half | hifloat4x2_t |
| bfloat16_t | fp4x2_e2m1_t |
| bfloat16_t | hifloat4x2_t |
| fp8_e4m3fn_t | fp4x2_e2m1_t |
| fp8_e4m3fn_t | hifloat4x2_t |
| hifloat4x2_t | hifloat4x2_t |

其中hifloat4x2_t相关输入依赖9201架构新增的hifloat4x2_t数据类型，参见[其他增强说明](#数据类型)。

可参考以下资料：

- 基础API：[Mmad](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/Mmad.md)、[MmadMx](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md)。
- C API：[asc_mmad](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md)、[asc_mmad_mx](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad_mx_arch_9201.md)。

### 新增复合计算微指令<a name="section_fused_micro_op"></a>

#### 特性应用场景说明

9201架构的复合计算微指令家族新增Sub类、Neg类接口，并提供Fused（融合）版本，融合计算中间积不做额外舍入，可提升计算精度。

#### 功能说明

9201架构新增的复合计算微指令（Reg矢量计算）见下表。

**表 4**  新增复合计算微指令

| 接口 | 计算公式 |
| --- | --- |
| [MulDstSub](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/MulDstSub.md) | $dstReg_i = srcReg1_i - srcReg0_i \times dstReg_i$ |
| [NegMulDstAdd](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/NegMulDstAdd.md) | $dstReg_i = -srcReg0_i \times dstReg_i - srcReg1_i$ |
| [NegMulDstSub](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/NegMulDstSub.md) | $dstReg_i = srcReg0_i \times dstReg_i - srcReg1_i$ |
| [FusedMulSubDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedMulSubDst.md) | $dstReg_i = dstReg_i - srcReg0_i \times srcReg1_i$ |
| [FusedNegMulAddDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedNegMulAddDst.md) | $dstReg_i = -srcReg0_i \times srcReg1_i - dstReg_i$ |
| [FusedNegMulSubDst](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/FusedNegMulSubDst.md) | $dstReg_i = srcReg0_i \times srcReg1_i - dstReg_i$ |

### 交织/解交织接口新增单输出形态<a name="section_interleave_v2"></a>

#### 特性应用场景说明

数据交织/解交织（如双流数据合并与拆分）场景中，3510架构的Interleave、DeInterleave接口将两个源操作数的元素交织后写入两个目的操作数（dst0/dst1）。9201架构新增单输出形式。

#### 功能说明

可参考以下资料：

- 基础API：[Interleave](../../../api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/Interleave.md)、[DeInterleave](../../../api/SIMD-API/basic_api/reg_vector_compute/MaskReg_compute/DeInterleave.md)。
- C API：[asc_intlv](../../../api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_intlv.md)、[asc_deintlv](../../../api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_deintlv.md)。

### Cast新增FP8相关转换通路与ReciprocalCast<a name="section_cast_ext"></a>

#### 特性应用场景说明

9201架构扩展了Cast的转换通路，并新增[ReciprocalCast](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ReciprocalCast.md)接口。

#### 功能说明

[Cast](../../../api/SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md)（矢量计算）新增的转换通路见下表。

**表 5**  Cast新增转换通路

| 源数据类型 | 目的数据类型 | 支持的roundMode |
| --- | --- | --- |
| half | fp8_e4m3fn_t | CAST_RINT |
| half | fp8_e5m2_t | CAST_RINT |
| bfloat16_t | fp8_e4m3fn_t | CAST_RINT |
| bfloat16_t | fp8_e5m2_t | CAST_RINT |
| bfloat16_t | fp8_e8m0_t | CAST_CEIL/CAST_TRUNC |
| bfloat16_t | fp8_e6m2_t | CAST_RINT |
| fp8_e8m0_t | bfloat16_t | CAST_NONE |
| fp8_e6m2_t | bfloat16_t | CAST_NONE |

其中fp8_e8m0_t与bfloat16_t的双向转换在3510架构上为软件仿真实现，9201架构提供硬件转换通路。

[ReciprocalCast](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ReciprocalCast.md)（Reg矢量计算）将源操作数按元素取倒数后转换类型，当前支持fp8_e6m2_t到bfloat16_t。

可参考以下资料：

- 基础API：[Cast](../../../api/SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md)、[ReciprocalCast](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ReciprocalCast.md)。
- C API：[asc_half2e4m3_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2e4m3_rn.md)、[asc_half2e5m2_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2e5m2_rn.md)、[asc_bfloat162e4m3_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e4m3.md)、[asc_bfloat162e5m2_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e5m2.md)、[asc_bfloat162e8m0_ru](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e8m0.md)、[asc_bfloat162e8m0_rz](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e8m0.md)、[asc_bfloat162e6m2_rn](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e6m2.md)、[asc_e8m02bfloat16](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_e8m02bfloat16.md)、[asc_e6m22bfloat16](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_e6m22bfloat16.md)、[asc_rcpe6m22bfloat16](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_rcpe6m22bfloat16.md)。

### ExpSub新增(half, half)数据类型支持<a name="section_expsub"></a>

#### 特性应用场景说明

9201架构新增（half, half）组合（half输入、half输出），可降低输出数据的位宽与后续搬运开销。

#### 功能说明

- [ExpSub](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/ExpSub.md)（Reg矢量计算）新增（half, half）数据类型组合，源操作数与目的操作数均为half。half类型一次计算最多处理64个元素，mask以偶数位为准。
- [ExpSub（ISASI）](../../../api/SIMD-API/basic_api/memory_vector_compute/composite_compute/ExpSub_ISASI.md)同步新增该组合。

### 新增PackDataBlock接口<a name="section_pack_data_block"></a>

#### 特性应用场景说明

9201架构新增PackDataBlock接口。

#### 功能说明

[PackDataBlock](../../../api/SIMD-API/basic_api/reg_vector_compute/data_compression/PackDataBlock.md)（Reg矢量计算）将源操作数每个DataBlock（32B）中的最低位元素写入目的操作数的低位，支持int16_t、uint16_t、half、int32_t、uint32_t、float、int64_t、uint64_t数据类型。

### Reg矢量计算Gather索引新增int4x2_t<a name="section_gather_int4x2"></a>

#### 特性应用场景说明

Gather根据索引值按元素收集数据 $dstReg[i] = srcReg[indexReg[i]]$。9201架构上索引值额外支持int4x2_t数据类型，适配4bit索引的收集场景。

#### 功能说明

可参考以下资料：

- 基础API：[Gather](../../../api/SIMD-API/basic_api/reg_vector_compute/scatter_operations/Gather.md)。
- C API：[asc_gather](../../../api/SIMD-API/c_api/reg_compute/reg_gather/asc_gather.md)。

### 双操作数MergingMode硬件化<a name="section_merging_mode"></a>

#### 特性应用场景说明

3510架构上部分接口的MERGING模式为软件仿真实现，存在额外开销，9201架构将VMAX、VMIN、VADD及Cast部分通路的双操作数MergingMode改为硬件直接支持，参数直接透传，使用方式不变。

#### 功能说明

- 受益接口包括Add、Max、Min（对应VADD/VMAX/VMIN双操作数形式）及Cast的部分转换通路。例如Reg矢量计算的Cast在half与int4x2_t等转换路径上，9201架构支持MaskMergeMode::MERGING。
- C API层通过重载形式提供该能力：asc_add的asc_add_merge、asc_max的asc_max_m、asc_min的asc_min_m，以及asc_half2int4x2、asc_half2int8、asc_float2e4m3等类型转换接口的_merge形式，均为9201架构专属。

可参考以下资料：

- 基础API：[Add](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Add.md)、[Max](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Max.md)、[Min](../../../api/SIMD-API/basic_api/reg_vector_compute/basic_arithmetic/Min.md)、[Cast](../../../api/SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md)（部分通路）。
- C API：[asc_add](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_add.md)、[asc_max](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_max.md)、[asc_min](../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_min.md)、[asc_half2int4x2](../../../api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2int4x2.md)。

### 新增Early Start能力<a name="section_early_start"></a>

#### 特性应用场景说明

同一AI Core上连续执行多个算子任务时，后一个任务需等待前一个任务完全结束后才能启动，任务间存在头开销。9201架构支持Early Start能力：算子头开销中逻辑上不依赖前序算子的部分可以与前序算子的计算并发执行，使相邻两个算子部分并发执行，优化端到端时延。

#### 功能说明

9201架构wait_prev_task与get_next_task指令硬件化：

- get_next_task由编译器自动在END指令前插入，开发者无需感知。
- wait_prev_task通过[WaitPreTaskEnd](../../../api/SIMD-API/basic_api/sync_control/inter_task_sync/WaitPreTaskEnd.md)接口调用。9201架构上该接口直调编译器底层接口、仅提供PIPE_S（Scalar流水）控制，其余流水类型由编译器插入。

### ICache预加载粒度可配置<a name="section_icache_preload"></a>

#### 特性应用场景说明

[ICachePreLoad（ISASI）](../../../api/SIMD-API/basic_api/cache_control/ICachePreLoad_ISASI.md)用于从GM预加载指令到ICache，减少取指缺失开销。3510架构的预加载粒度为2KB；9201架构ICache粒度细化为512B，接口模板参数新增512B取值，开发者可按算子指令分布选择预加载粒度。

#### 功能说明

可参考以下资料：

- 基础API：[ICachePreLoad（ISASI）](../../../api/SIMD-API/basic_api/cache_control/ICachePreLoad_ISASI.md)。
- C API：[asc_icache_preload](../../../api/SIMD-API/c_api/cache_ctrl/asc_icache_preload.md)。

### 新增多CacheLine数据预加载<a name="section_multi_cacheline_preload"></a>

#### 特性应用场景说明

DC_PRELOAD（数据预加载）将GM数据提前加载到DCache，用于掩盖后续访问延迟。3510架构单条指令仅能预加载一个CacheLine，预取大段连续数据需下发多条指令。9201架构DC_PRELOAD支持单指令加载多个CacheLine，基础API层新增MultiDataCachelinePreload接口，减少指令条数与下发开销。

#### 功能说明

可参考以下资料：

- 基础API：[MultiDataCachelinePreload](../../../api/SIMD-API/basic_api/cache_control/MultiDataCachelinePreload.md)。
- C API：[asc_multi_datacache_preload](../../../api/SIMD-API/c_api/cache_ctrl/asc_multi_datacache_preload.md)。

### 新增LocalMemPool内存池管理<a name="section_local_mem_pool"></a>

#### 特性应用场景说明

多个算子或子任务复用同一块片上物理内存（UB、L1、L0A、L0B、L0C、BIAS、FIXBUF）时，需要按段划分并动态分配释放。9201架构硬件新增BMU（Buffer Management Unit）段管理能力，基础API层新增LocalMemPool内存池接口，支持将一块物理内存按BMU段划分为多个内存池（MemPool）并动态分配或释放。

#### 功能说明

- [Init](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/Init.md)：将物理内存按BMU段划分为多个MemPool并返回MemPool对象元组，必须在分配/释放前调用。
- [Alloc](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/Alloc.md)/[AllocBulk](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/AllocBulk.md)：从MemPool分配LocalTensor，分别按字节长度与BMU段个数分配。
- [Free](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/Free.md)：释放Tensor并将内存归还MemPool，与Alloc/AllocBulk成对使用。
- LocalMemPool适用于静态Tensor编程场景，与LocalMemAllocator相比提供更底层的按段管理能力。完整说明参见[LocalMemPool简介](../../../api/SIMD-API/basic_api/resource_management/LocalMemPool/LocalMemPool_intro.md)。

### 新增分组同步<a name="section_group_sync"></a>

#### 特性应用场景说明

多核并行计算中，不同核之间可能存在阶段性的数据依赖。若每次都进行全核同步，与当前阶段无关的核也会被纳入等待，既扩大了同步范围，也限制了不同核组独立推进。9201架构新增基于硬件同步资源的分组同步能力，基础API层新增GroupSync分组同步接口，支持将参与核按业务依赖划分为多个同步组：组内成员全部到达同步点后共同继续执行，不同组之间不互相等待。

#### 功能说明

- [GroupSync构造函数](../../../api/SIMD-API/basic_api/sync_control/group_sync/GroupSync_conductor.md)：创建GroupSync对象，配置同步组编号、组内成员数量和等待同步结果使用的IPC短寄存器。
- [Init](../../../api/SIMD-API/basic_api/sync_control/group_sync/Init.md)：完成分组同步依赖的硬件资源初始化，一个组内由一个核调用即可。
- [Sync](../../../api/SIMD-API/basic_api/sync_control/group_sync/Sync.md)：对同步组执行一次组同步，等待组内成员全部到达后继续执行，是分组同步的常用入口接口。
- [Arrive](../../../api/SIMD-API/basic_api/sync_control/group_sync/Arrive.md)/[Wait](../../../api/SIMD-API/basic_api/sync_control/group_sync/Wait.md)/[WaitAndClear](../../../api/SIMD-API/basic_api/sync_control/group_sync/WaitAndClear.md)：分别提交到达登记与等待请求，适用于需要分别控制到达与等待的场景。
- 完整说明参见[GroupSync简介](../../../api/SIMD-API/basic_api/sync_control/group_sync/GroupSync_intro.md)。

### 其他增强说明

除上述特性外，9201架构还提供以下增强能力

#### 架构规格

- 核配比：AIC:AIV由1:2变更为1:1（MIX场景默认1:1，MIX 1:2仅支持兼容模式）。
- UB容量：AIV的UB物理容量由256KB提升至384KB，UB Bank排布相对3510架构发生变化，[GetUBSizeInBytes](../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetUBSizeInBytes.md)/[GetRuntimeUBSize](../../../api/SIMD-API/basic_api/tool_interface/system_resources_and_variables/GetRuntimeUBSize.md)返回376KB（384KB扣除8KB预留）。Bank冲突规避请参见[避免bank冲突（NPU架构版本9201）](../../operator_practice/simd_operator_optimization/memory_access/avoid_ub_bank_conflict/avoid_bank_conflict_npu_arch_9201.md)。
- L2 Cache容量由128MB提升至160MB。
- L0C容量：9201架构为256KB，无变化。
- 具体变化请参见[3510到9201架构变更](../9201_arch_migration/3510_to_9201_arch_changes.md)。

#### 数据类型

- 新增hifloat4x2_t和fp8_e6m2_t数据类型，具体请参见[数据类型介绍](../../../api/SIMD-API/basic_api/data_structures/builtin_data_types.md)。

#### 编译选项

以下编译选项已收录于[算子编译迁移指导](../9201_arch_migration/3510_to_9201_guide/op_compilation_migration.md)的新增编译参数表：

- `early-start-enable`：Early Start能力开关，开启后由编译器自动处理，详见[新增Early Start能力](#section_early_start)。
- `cce-aicore-scalar-init-stack-enable`：堆栈初始化开关。9201架构编译器默认在kernel入口插入初始化堆栈代码（对所有cache执行一次写0操作），设置为false可关闭，不设置或设置为true时触发。
- `ASCEND_OP_COMPATIBILITY_MODE`：MIX 1:2兼容模式，用于在9201架构上按3510核配比运行存量算子。
