# Reducing the Number of Movements in Non-contiguous Movement Scenarios

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:21:17.813Z pushedAt=2026-12-28T11:32:46.835Z nl=2 -->

[Priority] Medium

> [!NOTE] Note
> This performance optimization suggestion applies to the following product models:
> <!-- npu="950" id1 -->
> - Ascend 950PR&950DT products
> <!-- end id1 -->
>
> [!NOTE] Note
> The optimization suggestions described in this document do not depend on a specific API. For ease of understanding, the "Optimization Principle" section uses the APIs and terminology of the Basic API for description. For the specific implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

In non-contiguous transfer scenarios, you can use the loop mode of the **DataCopyPad** API and the multi-dimensional data movement API of DataCopy to reduce the number of data movement operations and optimize data movement performance.

### Reducing the Number of Non-contiguous Movements Using Loop Mode

[Description] The loop mode of the **DataCopyPad** API supports a two-level loop. Assume we want to move eight 48B data blocks in the following way:

<img src="../../../figures/copy_opt.png" alt="" width="920px" height="130px">

[Negative example] Initiate four **DataCopyPad** movements separately, each handling two data blocks.

**Figure 1**  Transfer using multiple DataCopyPad API calls    
<img src="../../../figures/dcpad_api.png" alt="Transfer using multiple DataCopyPad APIs" width="920px" height="220px">

[Positive example] Using the loop mode for transfer

**Figure 2**  Transfer using loop mode    
<img src="../../../figures/loop_copy.png" alt="Transfer using Loop mode" width="920px" height="291px">

[Summary] When padding of different sizes needs to be inserted between data blocks, using loop mode instead of group-by-group movement can reduce the number of transfer instructions and improve performance.

### Using Multi-dimensional Data Movement to Reduce the Number of Non-contiguous Movements

[Description] Assume that we want to move two 8-byte data blocks in the manner shown in the following figure:

**Figure 3**  Data before and after movement    
<img src="../../../figures/copy_data.png" alt="data before and after movement" width="920px" height="175px">

[Negative example] Using multiple **DataCopyPad** calls for the transfer

**Figure 4**  Using multiple **DataCopyPad** calls for the transfer    
<img src="../../../figures/dcpad_copy.png" alt="using multiple movements to perform movement" width="920px" height="260px">

[Positive example] Using multi-dimensional data movement

One movement describes the multi-dimensional stride and fill.

**Figure 5**  Data before and after movement    
<img src="../../../figures/copy_data_56.png" alt="data before and after movement-56" width="600px" height="207px">

[Summary] Using multi-dimensional data movement can reduce the number of movement instructions in some scenarios, thereby improving performance.

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

In the two-level loop example, the original 96/128B and 192/288B source/destination strides are retained; before the call, the UB gap is preset to zero and synchronized. In the multi-dimensional fill example, two 8B data blocks are moved into a 4x4 float layout, with the two middle rows each retaining two effective elements. In both examples, `Batch=false` serves as the negative example and `Batch=true` as the positive example.

```cpp
#include "c_api/asc_simd.h"
template <bool Batch>
__aicore__ inline void CopyLoopC(__ubuf__ float* dst, __gm__ float* src)
{
    constexpr auto cache = asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM;
    if constexpr (Batch) {
        asc_set_gm2ub_loop_size(2, 2);
        asc_set_gm2ub_loop1_stride(96, 128);
        asc_set_gm2ub_loop2_stride(192, 288);
        asc_copy_gm2ub_align(dst, src, 2, 48, 0, 0, false, cache, 48, 48);
        asc_set_gm2ub_loop_size(1, 1);
    } else {
        constexpr uint32_t offset[] = {0, 32, 72, 104};
        for (uint16_t i = 0; i < 4; ++i) {
            asc_copy_gm2ub_align(dst + offset[i], src + i * 24,
                2, 48, 0, 0, false, cache, 48, 48);
        }
    }
}

template <bool Batch>
__aicore__ inline void CopyPaddedC(__ubuf__ float* dst, __gm__ float* src)
{
    constexpr auto cache = asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM;
    if constexpr (Batch) {
        asc_set_ndim_loop0_stride(1, 1);
        asc_set_ndim_loop1_stride(4, 2);
        asc_set_ndim_loop2_stride(0, 0);
        asc_set_ndim_loop3_stride(0, 0);
        asc_set_ndim_loop4_stride(0, 0);
        asc_ndim_pad_count_config config{};
        config.loop1_lp_count = 1;
        config.loop1_rp_count = 1;
        asc_set_ndim_pad_count(config);
        asc_set_ndim_pad_value(0.0f);
        asc_ndim_copy_dci();
        asc_ndim_copy_gm2ub(dst, src, 2, 2, 1, 1, 1, 1, 1, true, cache);
    } else {
        asc_set_copy_pad_val(0.0f);
        asc_copy_gm2ub_align(dst, src, 1, 8, 5, 1, true, cache, 0, 0);
        asc_copy_gm2ub_align(dst + 8, src + 2, 1, 8, 1, 5, true, cache, 0, 0);
    }
}
```

[Negative example] Call the movement API multiple times to perform two-level loop movement

```cpp
CopyLoopC<false>(dst, src);
```

[Positive example] Using the loop mode for transfer

```cpp
CopyLoopC<true>(dst, src);
```

[Negative example] Call the movement API multiple times to handle multi-dimensional fill

```cpp
CopyPaddedC<false>(dst, src);
```

[Positive example] Using multi-dimensional data movement

```cpp
CopyPaddedC<true>(dst, src);
```

Before reading the UB result, wait for the move-in pipeline to complete.

<!-- end id50 -->

### Basic API

In the DataCopyExtParams of the first group of code, blockLen and srcStride are counted in bytes, and dstStride is counted in 32B DataBlocks. Each loop stride in LoopModeParams is counted in bytes, and the tensor subscripts and left/right fill counts are counted in elements. The Compact pattern does not use dstStride, which is set to 0, and the destination data blocks are arranged compactly by effective length. T must be a regular integer-byte type (such as half, float, or int8_t). The packing, subscript, and space calculation of 4bit types must be handled separately, and sizeof(T) here cannot be directly used for conversion. The second group of positive examples uses [multi-dimensional data movement](../../../../api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_GMToUB_NDDMA.md).

[Negative example] Calling the transfer API multiple times (using **DataCopyPad** as an example)

```cpp
__aicore__ inline void CopyIn3(){
constexpr uint16_t blockCount = 2;
constexpr uint32_t blockLenBytes = 48;
constexpr uint32_t copyBytes = blockCount * blockLenBytes;
constexpr uint32_t dstGap1Bytes = 32;
constexpr uint32_t dstGap2Bytes = 64;
constexpr uint32_t dstGap3Bytes = 32;
constexpr uint32_t srcOffset1 = copyBytes / sizeof(T);
constexpr uint32_t srcOffset2 = 2 * copyBytes / sizeof(T);
constexpr uint32_t srcOffset3 = 3 * copyBytes / sizeof(T);
constexpr uint32_t dstOffset1 = (copyBytes + dstGap1Bytes) / sizeof(T);
constexpr uint32_t dstOffset2 = (2 * copyBytes + dstGap1Bytes + dstGap2Bytes) / sizeof(T);
constexpr uint32_t dstOffset3 = (3 * copyBytes + dstGap1Bytes + dstGap2Bytes + dstGap3Bytes) / sizeof(T);
AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
AscendC::Duplicate<T>(xLocal, 0, count);
AscendC::DataCopyExtParams dataCopyParams;
dataCopyParams.blockCount = blockCount;
dataCopyParams.blockLen = blockLenBytes;
dataCopyParams.srcStride = 0;
dataCopyParams.dstStride = 0;
dataCopyParams.rsv = 0;
AscendC::DataCopyPadExtParams<T> dataCopyPadParams;
dataCopyPadParams.isPad = 0;
dataCopyPadParams.leftPadding = 0;
dataCopyPadParams.rightPadding = 0;
dataCopyPadParams.paddingValue = 0;
AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(xLocal, xGm, dataCopyParams, dataCopyPadParams);
AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(
    xLocal[dstOffset1], xGm[srcOffset1], dataCopyParams, dataCopyPadParams);
AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(
    xLocal[dstOffset2], xGm[srcOffset2], dataCopyParams, dataCopyPadParams);
AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(
    xLocal[dstOffset3], xGm[srcOffset3], dataCopyParams, dataCopyPadParams);
inQueueX.EnQue<T>(xLocal);
}
```

[Positive example] Using the loop mode for transfer

```cpp
__aicore__ inline void CopyIn3(){
AscendC::LoopModeParams loopModeParams;
loopModeParams.loop1Size = 2;
loopModeParams.loop2Size = 2;
loopModeParams.loop1SrcStride = 96;
loopModeParams.loop1DstStride = 128;
loopModeParams.loop2SrcStride = 192;
loopModeParams.loop2DstStride = 288;
AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
AscendC::Duplicate<T>(xLocal, 0, count);
AscendC::DataCopyExtParams dataCopyParams;
dataCopyParams.blockCount = 2;
dataCopyParams.blockLen = 48;
dataCopyParams.srcStride = 0;
dataCopyParams.dstStride = 0;
dataCopyParams.rsv = 0;
AscendC::DataCopyPadExtParams<T> dataCopyPadParams;
dataCopyPadParams.isPad = 0;
dataCopyPadParams.leftPadding = 0;
dataCopyPadParams.rightPadding = 0;
dataCopyPadParams.paddingValue = 0;
AscendC::SetLoopModePara(loopModeParams, AscendC::DataCopyMVType::OUT_TO_UB);
AscendC::DataCopyPad<T, AscendC::PaddingMode::Compact>(xLocal, xGm, dataCopyParams, dataCopyPadParams);
AscendC::ResetLoopModePara(AscendC::DataCopyMVType::OUT_TO_UB);
inQueueX.EnQue<T>(xLocal);
}
```

[Negative example] Using multiple **DataCopyPad** calls for the transfer

```cpp
__aicore__ inline void CopyIn5(){
constexpr uint32_t blockLenBytes = 8;
constexpr uint8_t leftPadding = 5;
constexpr uint8_t rightPadding = 1;
constexpr uint32_t srcOffset = blockLenBytes / sizeof(T);
constexpr uint32_t dstOffset =
    ((blockLenBytes + (leftPadding + rightPadding) * sizeof(T) + 31) / 32 * 32) / sizeof(T);
AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
AscendC::Duplicate<T>(xLocal, 0, count);
AscendC::DataCopyExtParams dataCopyParams;
dataCopyParams.blockCount = 1;
dataCopyParams.blockLen = blockLenBytes;
dataCopyParams.srcStride = 0;
dataCopyParams.dstStride = 0;
dataCopyParams.rsv = 0;
AscendC::DataCopyPadExtParams<T> dataCopyPadParams;
dataCopyPadParams.isPad = 1;
dataCopyPadParams.leftPadding = leftPadding;
dataCopyPadParams.rightPadding = rightPadding;
dataCopyPadParams.paddingValue = 0;
// First movement.
AscendC::DataCopyPad<T, AscendC::PaddingMode::Normal>(xLocal, xGm, dataCopyParams, dataCopyPadParams);
dataCopyPadParams.isPad = 1;
dataCopyPadParams.leftPadding = rightPadding;
dataCopyPadParams.rightPadding = leftPadding;
dataCopyPadParams.paddingValue = 0;
// Second movement.
AscendC::DataCopyPad<T, AscendC::PaddingMode::Normal>(
    xLocal[dstOffset], xGm[srcOffset], dataCopyParams, dataCopyPadParams);
inQueueX.EnQue<T>(xLocal);
}
```

[Positive example] Using multi-dimensional data movement

```cpp
__aicore__ inline void CopyIn6(){
AscendC::LocalTensor<T> xLocal = inQueueX.AllocTensor<T>();
AscendC::Duplicate<T>(xLocal, 0, count);
AscendC::NdDmaLoopInfo<2> loopInfo{{1, 2}, {1, 4}, {2, 2}, {1, 1}, {1, 1}};
AscendC::NdDmaParams<T, 2> params = {loopInfo, 0};
AscendC::NdDmaDci();
static constexpr AscendC::NdDmaConfig config = {false};
AscendC::DataCopy<T, 2, config>(xLocal, xGm, params);
inQueueX.EnQue<T>(xLocal);
}
```
