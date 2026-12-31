# Setting a Proper L2 CacheMode

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:15:42.035Z pushedAt=2026-12-29T02:20:27.164Z nl=2 -->

[Priority] High

> [!NOTE] Note
> This performance optimization guide applies to the following product models:
> <!-- npu="950" id1 -->
> - Ascend 950PR&950DT products
> <!-- end id1 -->
> <!-- npu="A3" id2 -->
> - Atlas A3 products
> <!-- end id2 -->
> <!-- npu="910b" id3 -->
> - Atlas A2 products
> <!-- end id3 -->

## Optimization Principle

[Description] L2 Cache is commonly used to cache frequently accessed data. Its physical location is shown in the following figure:

<img src="../../../figures/reduce_61.png" alt="" width="600px" height="469px">

The bandwidth of L2 Cache is several times higher than that of GM. Therefore, when data hits L2 Cache, the data transfer time is optimized by several times. Generally, the higher the L2 Cache hit rate, the better the operator performance. In actual access, you need to set a reasonable L2 CacheMode to ensure that repeatedly read data is cached in L2 Cache as much as possible.

### L2 Cache Access Principle and CacheMode Introduction

When data is moved in through the MTE2 unit, the typical L2 Cache access process is as follows:

<img src="../../../figures/reduce_62.png" alt="" width="600px" height="330px">

When data is moved out through the MTE3 or Fixpipe unit, the typical L2 Cache access process is as follows:

<img src="../../../figures/reduce_opt_63.png" alt="" width="600px" height="398px">

As shown in the preceding processes, when the total amount of accessed data exceeds the L2 Cache capacity, the AI Core replaces data in the L2 Cache. Due to the cache coherence requirement, the old data must be written back to the GM first during replacement (which occupies GM bandwidth). Only after the old data is written back can new data enter the L2 Cache.

Developers can set the **CacheMode** for the data to be accessed. For Global Memory data that is accessed only once, set its access state to not enter the L2 Cache. This allows the L2 Cache to be used more efficiently for caching data that needs to be read repeatedly, preventing one-time accessed data from replacing valid data.

## Implementation Under Different APIs

<!-- npu="950" id20 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

The following retains the scenario where the shapes of input x, input y, and output z are all (8192, 8192), and 48 cores perform row-wise partition into 6 parts and column-wise partition into 8 parts. The code shows the transfer block configuration of the current core, while the computation and inter-core partition follow the original process. When the input is accessed only once, the L2 cache of the input is disabled, and the output remains Normal.

Set the policy of each transfer instruction through the l2_cache_mode parameter of [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md).

```cpp
#include "c_api/asc_simd.h"
__aicore__ inline void CopyInputC(__ubuf__ half* local, __gm__ half* input, bool disable)
{
    auto mode = disable ? asc_load_l2_cache_mode::NOTALLOC_KEEP :
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM;
    asc_copy_gm2ub_align(local, input, 1, 2048, 0, 0, false, mode, 2048, 2048);
}
```

[Negative example]

```cpp
CopyInputC(xUb, xGm, false);
CopyInputC(yUb, yGm, false);
```

[Positive example]

```cpp
CopyInputC(xUb, xGm, true);
CopyInputC(yUb, yGm, true);
```

<!-- end id20 -->

### Basic API

#### Setting the L2 CacheMode

Ascend C provides the **SetL2CacheHint** API based on GlobalTensor, allowing you to specify the **CacheMode** as needed.

Consider the following scenario: construct the addition of two tensors, where the shapes of inputs x and y and output z are all \(8192, 8192\). For the complete sample, see the [sample for setting a reasonable L2 CacheMode](../../../../../../examples/01_simd_cpp_api/05_best_practices/00_vector_compute/add_high_performance).

[Negative example]

The total data size is 384 MB, where x: 128 MB; y: 128 MB; z: 128 MB.

48 cores are used for the computation, with row-direction partitioning into 6 parts and column-direction partitioning into 8 parts.

The CacheMode of the GlobalTensors corresponding to x, y, and z is all set to CACHE_MODE_NORMAL, which requires passing through the L2 cache. The total data size that needs to enter the L2 cache is 384 MB.

```cpp
xGm.SetGlobalBuffer((__gm__ half *)x + startM * totalN + startN, bufferSize);
yGm.SetGlobalBuffer((__gm__ half *)y + startM * totalN + startN, bufferSize);
zGm.SetGlobalBuffer((__gm__ half *)z + startM * totalN + startN, bufferSize);
```

[Positive example]

The total data size is 384 MB, where x: 128 MB; y: 128 MB; z: 128 MB.

48 cores are used for the computation, with row-direction partitioning into 6 parts and column-direction partitioning into 8 parts.

The CacheMode of the GlobalTensor corresponding to z is set to CACHE_MODE_NORMAL, and the CacheMode of the GlobalTensors corresponding to x and y is set to CACHE_MODE_DISABLE. Only z is set to require passing through the L2 cache. The total data size that needs to enter the L2 cache is 128 MB.

```cpp
xGm.SetGlobalBuffer((__gm__ half *)x + startM * totalN + startN, bufferSize);
yGm.SetGlobalBuffer((__gm__ half *)y + startM * totalN + startN, bufferSize);
zGm.SetGlobalBuffer((__gm__ half *)z + startM * totalN + startN, bufferSize);
// disable the L2 Cache mode of x and y
xGm.SetL2CacheHint(AscendC::CacheMode::CACHE_MODE_DISABLE);
yGm.SetL2CacheHint(AscendC::CacheMode::CACHE_MODE_DISABLE);
```

> [!NOTE] Note
> You can run the following command to obtain the performance data of the preceding example through the msOpProf tool and compare the results.
>
> ```bash
> msopprof --launch-count=2 --output=./prof ./execute_add_op
> ```
>
> Focus on the write bandwidth rates of aiv\_gm\_to\_ub\_bw\(GB/s\) and aiv\_main\_mem\_write\_bw\(GB/s\) in **Memory.csv**.
