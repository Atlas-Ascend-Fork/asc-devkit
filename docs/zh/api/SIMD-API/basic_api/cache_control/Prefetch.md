# Prefetch

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cache_control/Prefetch_res.md#id1 -->

## 功能说明

头文件路径为：`#include "basic_api/kernel_operator_cache_intf.h"`。

主动从源地址所在的特定GM地址预加载数据到L2 Cache中。数据仅预取到L2 Cache，**不写入L1/UB目的侧**，后续对同一GM地址的数据搬运可命中L2 Cache，从而降低访问延迟，如下图1[Prefetch功能介绍](#fig_prefetch)。

**图1** Prefetch功能介绍<a id="fig_prefetch" > </a>
![](../../../../guide/figures/prefetch_introduction.png)

提供两个重载：

- **对齐预取**：配合目的地址需要32B对齐的GM到UB[连续搬运](../data_move_guide/GM_UB_data_move.md#datacopygm与ub连续数据搬运)、[高维切分数据搬运](../data_move_guide/GM_UB_data_move.md#datacopygm与ub高维切分数据搬运)场景或GM到L1[连续搬运](../data_move_guide/GM_L1_or_L0_data_move.md#datacopygm与l1连续数据搬运)、[高维切分数据搬运](../data_move_guide/GM_L1_or_L0_data_move.md#datacopygm与l1高维切分数据搬运)场景，通过[PrefetchParams](#prefetch_param)描述。

- **ND2NZ/DN2NZ随路转换预取**：配合后续[GMToL1随路转换-ND2NZ搬运](../data_move_guide/GM_L1_or_L0_data_move.md#datacopygmtol1随路转换-nd2nz搬运)或[GMToL1随路转换-DN2NZ搬运](../data_move_guide/GM_L1_or_L0_data_move.md#datacopygmtol1随路转换-dn2nz搬运)场景，通过[PrefetchToNZParams](#prefetch_to_nz_param)描述。

## 函数原型

- 对齐预取原型：

  ```cpp
  template <typename T>
  __aicore__ inline void Prefetch(const GlobalTensor<T>& src, const PrefetchParams& prefetchParams)
  ```

- ND2NZ/DN2NZ预取原型：

  ```cpp
  template <typename T, PrefetchLayout layout>
  __aicore__ inline void Prefetch(const GlobalTensor<T>& src, const PrefetchToNZParams<layout>& prefetchToNZParams)
  ```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述                                                         |
| :----- | :----------------------------------------------------------- |
| T      | 源操作数的数据类型。支持的数据类型为：b8、b16、b32。 |
| layout | NZ预取路径的源格式选择，类型为`PrefetchLayout`枚举。<br>- `ROW_MAJOR`：源为ND格式，走ND2NZ预取路径。<br>- `COLUMN_MAJOR`：源为DN格式，走DN2NZ预取路径。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| :----- | :-------- | :--- |
| src | 输入 | 源操作数，类型为`GlobalTensor<T>`。 |
| prefetchParams | 输入 | 对齐burst预取参数，类型为PrefetchParams，描述burst数、单次burst长度与相邻burst间的stride。详细说明请参考表3 [PrefetchParams结构体参数定义](#prefetch_param)。 |
| prefetchToNZParams | 输入 | ND2NZ/DN2NZ多矩阵预取参数，类型为PrefetchToNZParams\<layout\>，描述矩阵数目、N/D维度与源侧stride。详细说明请参考表4 [PrefetchToNZParams结构体参数定义](#prefetch_to_nz_param)。 |

**表3**  PrefetchParams结构体参数定义<a id="prefetch_param"> </a>

| 参数名 | 类型 | 描述 |
| :----- | :--- | :--- |
| burstNum | uint32_t | 预取的burst个数，取值范围：[1, 2^20-1] |
| burstLen | uint32_t | 单次burst长度，单位为Byte，取值范围：[1, 2^20-1] |
| srcStride | int64_t | 相邻连续数据块的首地址间隔，单位为Byte，取值范围：[0, 2^40-1] |

**表4**  PrefetchToNZParams结构体参数定义 <a id="prefetch_to_nz_param"> </a>

| 参数名 | 类型 | 描述 |
| :----- | :--- | :--- |
| matrixNum | uint16_t | 矩阵数目。 |
| nValue | uint16_t | 矩阵的行数N。 |
| dValue | uint32_t | 矩阵的列数D，取值范围：[1, 2^20-1]。 |
| srcMatrixStride | uint64_t | 相邻矩阵起始地址间的数据偏移，单位为元素个数，取值范围：[1, (2^40-1)/sizeof(T)]。 |
| srcDValue | uint64_t | 同一矩阵内相邻行起始地址间的数据偏移，单位为元素个数，取值范围：[0, (2^40-1)/sizeof(T)]。 |

## 返回值说明

无

## 数据类型

支持b8、b16、b32。

## 约束说明

- 在调用Prefetch接口时，必须保证预取地址数据范围有效。

- `PrefetchParams::burstLen`必须是`sizeof(T)`的整数倍。

- [SetL2CacheHint](../data_structures/GlobalTensor/SetL2CacheHint.md)设置的cache mode不会影响本接口行为，对于某块GM地址，即使通过SetL2CacheHint设置cache mode为CACHE_MODE_DISABLE，仍然可以通过Prefetch将数据主动加载到L2 Cache中。

- 通过[SetL2CacheHint](../data_structures/GlobalTensor/SetL2CacheHint.md)设置cache mode为CACHE_MODE_PERSISTENT的数据会持续驻留在L2 Cache中，影响Prefetch接口可用的缓存容量，当缓存容量不足时，会频繁触发Cache Line淘汰，导致性能下降。

- 当L2 Cache容量耗尽，触发缓存淘汰时，预取的L2 Cache淘汰优先级与正常数据搬运时加载的缓存淘汰优先级保持一致。

- L2 Cache为核间共享，不存在多核缓存副本之间的不一致行为，但是Prefetch并不能保证预取的数据就是期望的，具体可以参考[缓存一致性](../../../../../zh/guide/programming_guide/advanced_programming/memory_model/cache_coherence.md)。

- Prefetch不保证后续数据搬运必定命中L2 Cache。其性能收益效果受L2 Cache可用容量、其他任务的竞争、访存模式等因素影响。

- 随机访问、下一地址无法提前确定、计算极短、数据只访问一次或L2 Cache竞争明显的场景，通常不适合使用Prefetch特性。

## 调用示例

- 场景一：对齐预取

  ```cpp
  // src为核函数传入的源数据GM地址。
  AscendC::GlobalTensor<float> srcGlobal;
  srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ float*>(src));
  AscendC::PrefetchParams prefetchParams;
  prefetchParams.burstNum = 1;
  prefetchParams.burstLen = 128;
  prefetchParams.srcStride = 0;
  AscendC::Prefetch<float>(srcGlobal, prefetchParams);
  ```

- 场景二：ND2NZ随路转换预取

  ```cpp
  // src为核函数传入的源数据GM地址。
  AscendC::GlobalTensor<half> aGM;
  aGM.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(src));
  uint16_t m = 32;
  uint16_t k = 32;
  AscendC::PrefetchToNZParams<AscendC::PrefetchLayout::ROW_MAJOR> prefetchToNZParams;
  prefetchToNZParams.matrixNum = 1;
  prefetchToNZParams.nValue = m;
  prefetchToNZParams.dValue = k;
  prefetchToNZParams.srcMatrixStride = static_cast<uint64_t>(m) * k;
  prefetchToNZParams.srcDValue = k;
  AscendC::Prefetch<half, AscendC::PrefetchLayout::ROW_MAJOR>(aGM, prefetchToNZParams);
  ```

- 场景三：DN2NZ随路转换预取

  ```cpp
  // src为核函数传入的源数据GM地址。
  AscendC::GlobalTensor<half> bGM;
  bGM.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(src));
  uint16_t n = 32;
  uint16_t k = 32;
  AscendC::PrefetchToNZParams<AscendC::PrefetchLayout::COLUMN_MAJOR> prefetchToNZParams;
  prefetchToNZParams.matrixNum = 1;
  prefetchToNZParams.nValue = n;
  prefetchToNZParams.dValue = k;
  prefetchToNZParams.srcMatrixStride = static_cast<uint64_t>(n) * k;
  prefetchToNZParams.srcDValue = k;
  AscendC::Prefetch<half, AscendC::PrefetchLayout::COLUMN_MAJOR>(bGM, prefetchToNZParams);
  ```
