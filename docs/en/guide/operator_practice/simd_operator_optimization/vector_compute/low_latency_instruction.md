# Selecting Low-Latency Instructions to Optimize Reduction Operation Performance

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:25:25.724Z pushedAt=2026-12-28T11:32:46.838Z nl=2 -->

[Priority] High

> [!NOTE] Note
> The optimization suggestions described in this document do not depend on a specific API. For ease of understanding, the "optimization principle" section uses the APIs and terms of the Basic API for description. For the implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

Instruction execution latency refers to the time consumed from the start of an instruction's execution to its complete finish (that is, when all operations end and the result becomes available). It directly affects the response speed and real-time performance of a program. In latency-sensitive scenarios, reducing instruction execution latency is the key to improving performance. Taking the reduction operation as an example, the following describes the performance comparison of several reduction schemes, so that developers can select a higher-performance scheme based on the specific data scale and scenario when using reduction instructions.

### Comparison Between the Binary Accumulation Scheme and the Reduction Instruction Scheme

According to the single-instruction performance test data (which developers can test by themselves), the latency of reduction instructions such as **ReduceRepeat** is about 2 to 5 times that of the **Add** instruction. Therefore, for reduction operations on contiguous data, a combination of the **Add** instruction and the **ReduceRepeat** instruction can be used to optimize the overall performance. This scheme is referred to as the **binary accumulation scheme**, and is described as follows:

- Binary accumulation: Divide the data into two parts and use the **Add** instruction to add the two parts. Divide the result into two parts again and continue to use the **Add** instruction for accumulation. Repeat this process.
- When the amount of data after binary accumulation is less than or equal to 256 bytes (the data operation amount of one repeat in one **ReduceRepeat** instruction), use the **ReduceRepeat** instruction to obtain the reduction result in a single execution.

Assume that the input data type is float and the shape is \(5, 256\). The following figure shows the execution process of one row of data:

**Figure 1**  Binary accumulation scheme diagram    
![](../../../figures/reduce_best_practice.png "Binary accumulation scheme diagram")

Execute the preceding process for each row separately to obtain the final reduction result, that is, data with the shape \(m, k\). After the reduction is complete, the shape is \(m, 1\).

Because the **ReduceSum** API may be implemented by combining multiple instructions, generally, in scenarios with a large amount of data and many loops, the performance of the binary accumulation scheme \> the performance of the **ReduceRepeat** single-instruction operation \> the performance of the **ReduceSum** API. However, in scenarios with a small amount of data or a special shape, the schemes need to be analyzed separately based on conditions such as the instruction execution time and the number of executed instructions.

The following provides the core code snippets and performance data comparison between the binary accumulation scheme and the reduction instruction schemes. For the complete sample, see [ReduceCustom](../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/reduce).

[Performance data]

When the input shape is 30000 and the data type is float, the performance data comparison of the following examples is as follows. The data unit is cycle, which is obtained through the **GetSystemCycle** API.

| Binary Accumulation Scheme | ReduceRepeat Single-Instruction Operation |
| :--- | :--- |
| 172 | 242 |

[Binary accumulation scheme code example](#basic_reduce_example_0).

[ReduceRepeat single-instruction operation code example](#basic_reduce_example_1).

### Comparison Between ReduceDataBlock and ReduceRepeat Reduction Schemes

Further testing and analysis show that the execution efficiency of the single-instruction **ReduceDataBlock** is higher than that of **ReduceRepeat**. Therefore, depending on the shape, different instruction combinations can achieve better execution performance.

For example, for data of the float type with a shape size of 256, the reduction result can be obtained in the following three ways:

- Use **ReduceRepeat** twice;
- Use **ReduceDataBlock** three times;
- Use one **ReduceDataBlock** operation plus one **ReduceRepeat** operation.

By analyzing the single-instruction performance data (which developers can test on their own), it can be seen that the performance of one **ReduceDataBlock** operation plus one **ReduceRepeat** operation is better than that of using **ReduceRepeat** twice, and also better than the scheme of using **ReduceDataBlock** three times.

The following provides the core code snippets and performance data comparison of the three methods above. For the complete sample, see [ReduceCustom](../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/reduce).

[Performance data]

The input shape is 256 and the data type is float. The performance data of the following example is as follows:

**Table 1** Performance data of the three reduction operations: using **ReduceRepeat** twice, using **ReduceDataBlock** three times, and using one **ReduceDataBlock** plus one **ReduceRepeat** (total time of 100 loops)

| Using ReduceRepeat Twice | Using ReduceDataBlock Three Times | Using One ReduceDataBlock Plus One ReduceRepeat |
| :--- | :--- | :--- |
| 13us | 13.94us | 8.44us |

[Example of using ReduceRepeat twice](#basic_reduce_example_2).

[Example of using ReduceDataBlock three times](#basic_reduce_example_3).

[Example of using ReduceDataBlock + ReduceRepeat](#basic_reduce_example_4).

## Implementations Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to Ascend 950PR&950DT products.

### C API

#### Binary Accumulation and Hierarchical Reduction of 30000 Floats

The original control scale of 30000 floats is retained below. The input UB is allocated for 32768 floats. The function first clears the trailing 2768 elements to zero, and then compares binary accumulation with level-by-level whole-register reduction. Both writing styles cover all valid inputs. src is a reusable workspace and is overwritten during the execution process. The positive and negative examples must each reload the same input separately. dst reserves at least 8 floats. src and dst do not overlap, and their start addresses are 32-byte aligned. Before the call, wait for the GM-to-UB copy-in to complete. Before copying out the result, wait for the VF to complete. The original performance data corresponds to the Basic API implementation, and the C API latency must be measured separately.

```cpp
#include "c_api/asc_simd.h"
template <bool Binary>
__simd_vf__ inline void ReduceLongC(__ubuf__ float* src, __ubuf__ float* dst)
{
    vector_float zero, result;
    asc_duplicate_scalar(zero, 0.0f);
    vector_store_unalign padding;
    for (uint16_t i = 0; i < 44; ++i) {
        uint32_t offset = uint32_t(i) * 64;
        uint32_t count = 2768 - offset < 64 ? 2768 - offset : 64;
        asc_storeunalign(src + 30000 + offset, padding, zero, count);
    }
    asc_storeunalign_post(src + 30000, padding, 2768);
    asc_mem_bar(VST_VLD);
    auto all = asc_create_mask_b32(PAT_ALL);
    if constexpr (Binary) {
        uint32_t halfLength = 16384;
        // After 9 rounds of binary addition, 64 elements remain from 32768 elements.
        for (uint16_t stage = 0; stage < 9; ++stage) {
            for (uint16_t block = 0; block < halfLength / 64; ++block) {
                uint32_t offset = uint32_t(block) * 64;
                vector_float left, right, sum;
                asc_loadalign(left, src + offset);
                asc_loadalign(right, src + halfLength + offset);
                asc_add(sum, left, right, all);
                asc_storealign(src + offset, sum, all);
            }
            asc_mem_bar(VST_VLD);
            halfLength /= 2;
        }
        vector_float value;
        asc_loadalign(value, src);
        asc_reduce_sum(result, value, all);
    } else {
        uint32_t length = 32768;
        // Level by level reduction: 32768 -> 512 -> 8 -> 1, partial sums are compactly written back to the workspace.
        for (uint16_t stage = 0; stage < 3; ++stage) {
            uint32_t blocks = (length + 63) / 64;
            uint32_t remaining = length;
            vector_store_unalign partial;
            for (uint16_t block = 0; block < blocks; ++block) {
                vector_float value;
                asc_loadalign(value, src + uint32_t(block) * 64);
                asc_reduce_sum(result, value, asc_update_mask_b32(remaining));
                asc_storeunalign(src + block, partial, result, 1);
            }
            asc_storeunalign_post(src, partial, blocks);
            asc_mem_bar(VST_VLD);
            length = blocks;
        }
    }
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}
// Binary accumulation scheme: asc_vf_call<ReduceLongC<true>>(src, dst).
// Hierarchical reduction scheme: asc_vf_call<ReduceLongC<false>>(src, dst).
```

#### Reduction Combination of 256 Floats

The following comparison covers the writing styles of binary accumulation followed by whole-register reduction, hierarchical whole-register reduction, and reduction by 32B blocks followed by merging. Four 64-element registers cover one row, and the reduction result is written to the first element of the 32B-aligned output. Different floating-point summation orders may produce rounding differences.

```cpp
#include "c_api/asc_simd.h"
template <int Mode>
__simd_vf__ inline void ReduceRowC(__ubuf__ float* src, __ubuf__ float* dst)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    vector_float a, b, c, d, result;
    asc_loadalign(a, src); asc_loadalign(b, src + 64);
    asc_loadalign(c, src + 128); asc_loadalign(d, src + 192);
    if constexpr (Mode == 0) {
        asc_add(a, a, c, mask); asc_add(b, b, d, mask);
        asc_add(a, a, b, mask); asc_reduce_sum(result, a, mask);
    } else {
        if constexpr (Mode == 1) {
            asc_reduce_sum(a, a, mask); asc_reduce_sum(b, b, mask);
            asc_reduce_sum(c, c, mask); asc_reduce_sum(d, d, mask);
        } else {
            asc_reduce_sum_datablock(a, a, mask); asc_reduce_sum_datablock(b, b, mask);
            asc_reduce_sum_datablock(c, c, mask); asc_reduce_sum_datablock(d, d, mask);
        }
        asc_add(a, a, b, mask); asc_add(c, c, d, mask);
        asc_add(result, a, c, mask);
        if constexpr (Mode == 2) {
            asc_reduce_sum(result, result, asc_create_mask_b32(PAT_VL8));
        }
    }
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}
```

The comparison between three in-block reductions and "in-block reduction followed by whole-register reduction" is as follows, selecting `ThreeStages=true` and `ThreeStages=false` respectively. tmp is an independent, 32B-aligned UB temporary area of at least 64 floats, where the first 32 elements store the first-level partial sums and the remaining space ensures that complete register reads are legal.

```cpp
template <bool ThreeStages>
__simd_vf__ inline void BlockStagesC(__ubuf__ float* src, __ubuf__ float* dst, __ubuf__ float* tmp)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < 4; ++i) {
        vector_float v, part;
        asc_loadalign(v, src + i * 64);
        asc_reduce_sum_datablock(part, v, mask);
        asc_storealign(tmp + i * 8, part, asc_create_mask_b32(PAT_VL8));
    }
    asc_mem_bar(VST_VLD);
    vector_float partial, result;
    asc_loadalign(partial, tmp);
    if constexpr (ThreeStages) {
        asc_reduce_sum_datablock(result, partial, asc_create_mask_b32(PAT_VL32));
        asc_reduce_sum_datablock(result, result, asc_create_mask_b32(PAT_VL4));
    } else {
        asc_reduce_sum(result, partial, asc_create_mask_b32(PAT_VL32));
    }
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}
```

<!-- end id50 -->

### Basic API

[Binary Accumulation Scheme]<a id="basic_reduce_example_0"></a>

```cpp
__aicore__ inline void BinaryReduceSumImpl(const AscendC::LocalTensor<float>& dst, const AscendC::LocalTensor<float>& src, const uint32_t bsLength, const uint32_t hLength)
{
// src is two-dimensional data with shape (bsLength, hLength), and dst has shape (bsLength, 1).
AscendC::BinaryRepeatParams binaryParams;
AscendC::UnaryRepeatParams unaryParams;
AscendC::SetMaskCount();
for (uint32_t i = 0; i < bsLength; i++) {
    AscendC::LocalTensor<float> srcTmp = src[i * hLength];
    AscendC::LocalTensor<float> dstTmp = dst[i * hLength];
    uint32_t totalNum = hLength / 16 * 16;
    uint32_t remaining = hLength - totalNum;
    AscendC::LocalTensor<float> remainingTensor = srcTmp[totalNum];
    while (totalNum > ONE_REPEAT_FLOAT_SIZE) {
        uint32_t halfNum = AscendC::DivCeil(totalNum, 16) * DEFAULT_REP_STRIDE;
        AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, totalNum - halfNum);
        AscendC::Add<float, false>(dstTmp, srcTmp, srcTmp[halfNum], AscendC::MASK_PLACEHOLDER, 1, binaryParams);
        totalNum = halfNum;
        srcTmp = dstTmp;
    }
    if (remaining != 0 && hLength > ONE_REPEAT_FLOAT_SIZE) {
        AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, remaining);
        AscendC::Add<float, false>(dstTmp, dstTmp, remainingTensor, AscendC::MASK_PLACEHOLDER, 1, binaryParams);
    }
    AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, totalNum);
    AscendC::ReduceRepeat<AscendC::ReduceType::SUM, float, float, false>(dstTmp, srcTmp, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE,
        DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
}
AscendC::ResetMask();
AscendC::SetMaskNorm();
}
```

[ReduceRepeat Single Instruction Operation]<a id="basic_reduce_example_1"></a>

```cpp
__aicore__ inline void ReduceRepeatSumImpl(const AscendC::LocalTensor<float>& dst, const AscendC::LocalTensor<float>& src, const uint32_t bsLength, const uint32_t hLength)
{
// src is two-dimensional data with shape (bsLength, hLength), and dst has shape (bsLength, 1).
AscendC::SetMaskCount();
for (uint32_t i = 0; i < bsLength; i++) {
    uint32_t totalNum = hLength;
    AscendC::LocalTensor<float> srcTmp = src[i * hLength];
    AscendC::LocalTensor<float> dstTmp = dst[i * hLength];
    while (totalNum > 1) {
        AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, totalNum);
        AscendC::ReduceRepeat<AscendC::ReduceType::SUM, float, float, false>(dstTmp, srcTmp, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE,
            DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
        totalNum = AscendC::DivCeil(totalNum, ONE_REPEAT_FLOAT_SIZE);
        srcTmp = dstTmp;
    }
}
AscendC::ResetMask();
AscendC::SetMaskNorm();
}
```

[Two ReduceRepeat Operations]<a id="basic_reduce_example_2"></a>

```cpp
...
pipe.InitBuffer(calcBuf, totalLength * sizeof(DTYPE));
AscendC::LocalTensor<DTYPE> tempTensor1 = calcBuf.Get<DTYPE>();
const uint32_t repeatNum = (totalLength * sizeof(DTYPE) + REP_LEN - 1) / REP_LEN;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE>(0, totalLength);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE>(0, repeatNum);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```

[Three ReduceDataBlock Operations]<a id="basic_reduce_example_3"></a>

```cpp
...
static constexpr uint32_t BLK_LEN = 32;
TBuf<TPosition::VECCALC> calcBuf;
constexpr uint32_t c0Count = BLK_LEN / sizeof(DTYPE_X);
const uint32_t blockNum0 = (totalLength + c0Count - 1) / c0Count;
const uint32_t blockNum1 = (blockNum0 + c0Count - 1) / c0Count;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE_X>(0, totalLength);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE_X>(0, blockNum0);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(tempTensor1, tempTensor1, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE_X>(0, blockNum1);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```

[ReduceDataBlock + ReduceRepeat Operation]<a id="basic_reduce_example_4"></a>

```cpp
...
pipe.InitBuffer(calcBuf, totalLength * sizeof(DTYPE));
AscendC::LocalTensor<DTYPE> tempTensor1 = calcBuf.Get<DTYPE>();
constexpr uint32_t c0Count = BLK_LEN / sizeof(DTYPE);
const uint32_t blockNum0 = (totalLength + c0Count - 1) / c0Count;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE>(0, totalLength);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE>(0, blockNum0);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1,
DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```
