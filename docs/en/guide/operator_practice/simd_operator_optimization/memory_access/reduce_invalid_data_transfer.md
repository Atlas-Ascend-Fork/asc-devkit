# Reducing Invalid Data Transfer in Unaligned Scenarios

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:16:22.939Z pushedAt=2026-12-29T02:20:27.164Z nl=2 -->

[Priority] Medium

> [!NOTE] Note
> This performance optimization suggestion applies to the following models:
> <!-- npu="950" id1 -->
> - Ascend 950PR&950DT products
> <!-- end id1 -->

<!-- -->

> [!NOTE] Note
> The optimization suggestion described in this document does not depend on a specific API. For ease of understanding, the "Optimization Principle" section uses the APIs and terms of the Basic API for description. For the specific implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

[Description] In unaligned data copy scenarios, the Ascend 950PR&950DT products provide the DataCopyPad API at the Basic API level. This API supports two copy modes: Normal and Compact. When copying multiple data blocks that are not 32B-aligned, using the Compact mode can reduce the amount of invalid data copied and save bandwidth.

Assume that three data blocks need to be transferred, each with a size of 48B and a data type of float. Except for these three 48-byte data blocks, all other data is invalid.

[Negative example] Using the DataCopyPad API to perform Normal mode copy.

After the transfer, the data in the UB is as follows:

```text
[1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 0., 0., 0., 0.,
 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 0., 0., 0., 0.,
 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 0., 0., 0., 0.....]
```

**Figure 1**  Each data block is padded separately    
<img src="../../../figures/norm_copy.png" alt="Normal mode copy" width="920px" height="342px">

As shown in the figure, since each data block is 48B and not 32B-aligned, 16B of padding data must be inserted when transferring each data block to make the data 32B-aligned. As a result, 192B of data is transferred to the UB, including 48B of invalid data.

[Positive example] Switch to Compact mode copy for optimization.

After the transfer, the data in the UB is as follows:

```text
[1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1.,
 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1., 1.,
 1., 1., 0., 0., 0., 0....]
```

**Figure 2**  Data blocks are arranged contiguously and padded at the end    
<img src="../../../figures/compact_copy.png" alt="Compact mode copy" width="920px" height="274px">

According to the diagram of the compact-mode transfer, 160B of data is transferred in total, including 16B of invalid data.

[Summary] By comparison, when copying multiple data blocks that are not 32B-aligned, arranging them contiguously and padding only at the end can reduce the amount of invalid data and save bandwidth.

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id20 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

Use [asc_copy_gm2ub_align](../../../../api/SIMD-API/c_api/vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md). The source stride is fixed to 48B, and the destination strides are 64B and 48B respectively. The stride is the interval between the start addresses of adjacent blocks.

In Normal mode, the destination UB must reserve at least 192B; in Compact mode, at least 160B must be reserved. The left and right Padding parameters of Compact mode must be 0, and the destination stride is 48B. Alignment space is reserved only at the end of the three blocks of valid data as a whole. The address stride used in subsequent computation must be consistent with the selected mode. If the data after copy is consumed by the Vector pipeline, MTE2-to-Vector synchronization should be established before consumption. Wait for the Vector pipeline to complete before reusing the destination UB.

```cpp
#include "c_api/asc_simd.h"
template <bool Compact>
__aicore__ inline void CopyThreeBlocksC(__ubuf__ float* dst, __gm__ float* src)
{
    asc_set_copy_pad_val(0.0f);
    asc_copy_gm2ub_align(dst, src, 3, 48, 0, 0, true,
        asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, 48, Compact ? 48 : 64);
}
```

**Negative example** Use Normal mode to copy data

```cpp
CopyThreeBlocksC<false>(dst, src);
```

[Positive example] Using the Compact mode for optimization

```cpp
CopyThreeBlocksC<true>(dst, src);
```

<!-- end id20 -->

### Basic API

In the following, T is fixed to float. In Normal mode, UB is reserved at 64B for each block. In Compact mode, UB is reserved by padding the total length upward to 32B. count must cover the corresponding UB space.

[Negative example] Using the **DataCopyPad** API to transfer data in normal mode

```cpp
__aicore__ inline void CopyIn(){
    AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
    AscendC::Duplicate<T>(xLocal, 0, count);
    AscendC::DataCopyExtParams dataCopyParams;
    dataCopyParams.blockCount = 3;
    dataCopyParams.blockLen = 48; // unit is bytes
    dataCopyParams.srcStride = 0;
    dataCopyParams.dstStride = 0;
    AscendC::DataCopyPadExtParams<T> dataCopyPadParams;
    dataCopyPadParams.isPad = 1;
    dataCopyPadParams.leftPadding = 0;
    dataCopyPadParams.rightPadding = 0; // 48B data padded by hardware; Compact does not set left and right padding
    dataCopyPadParams.paddingValue = 0;
    AscendC::DataCopyPad<T, AscendC::PaddingMode::Normal>(xLocal, xGm, dataCopyParams, dataCopyPadParams);
    inQueueX.EnQue<T>(xLocal);
}
```

[Positive example] Using the Compact mode for optimization

```cpp
__aicore__ inline void CopyIn(){
    AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
    AscendC::Duplicate<T>(xLocal, 0, count);
    AscendC::DataCopyExtParams dataCopyParams;
    dataCopyParams.blockCount = 3;
    dataCopyParams.blockLen = 48; // unit is byte
    dataCopyParams.srcStride = 0;
    dataCopyParams.dstStride = 0;
    AscendC::DataCopyPadExtParams<T> dataCopyPadParams;
    dataCopyPadParams.isPad = 1;
    dataCopyPadParams.leftPadding = 0;
    dataCopyPadParams.rightPadding = 0; // 48B data padded by hardware; Compact does not set left and right padding
    dataCopyPadParams.paddingValue = 0;
    AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(xLocal, xGm, dataCopyParams, dataCopyPadParams);
    inQueueX.EnQue<T>(xLocal);
}
```
