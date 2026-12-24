# 选择低延迟指令，优化归约操作性能

【优先级】高

> [!NOTE] 说明
> 本文介绍的优化建议不依赖具体API。为便于理解，“优化原理”小节沿用Basic API的接口及术语进行说明；不同API下的具体实现请参见[不同API下的实现](#different_api_implementations)。

## 优化原理

指令执行延迟（Instruction Execution Latency）指的是一条指令从开始执行到完全完成（即所有操作结束，结果可用）所消耗的时间，它直接影响程序的响应速度和实时性。在延迟敏感的场景中，降低指令执行延迟是提升性能的关键。下文以归约操作为例，介绍了几种归约方案的性能对比，便于开发者在使用归约指令时，能够根据具体的数据规模和场景，选择性能更高的方案。

### 二分累加方案和归约类指令方案的对比

根据单指令性能测试数据（开发者可以自行测试）分析，ReduceRepeat等归约指令的延迟时间约为Add指令的2-5倍。因此，对于连续数据的归约操作，可以采用Add指令和ReduceRepeat指令的组合，以优化整体性能。该方案简称为**二分累加方案**，具体方案说明如下：

- 二分累加：将数据一分为二，使用Add指令将两部分数据相加；将相加后的结果再次一分为二，继续使用Add指令进行累加，重复此过程。
- 当二分累加后的数据量小于等于256Byte（ReduceRepeat一条指令一个Repeat的数据操作量），使用ReduceRepeat指令，一次执行得到归约结果。

假设输入数据的数据类型为float，shape为\(5, 256\)，下图展示了一行数据的执行过程：

**图1**  二分累加方案示意图    
![](../../../figures/reduce_best_practice.png "二分累加方案示意图")

将以上过程，针对每一行，各自执行，得到最终归约结果，即shape为\(m, k\)的数据，归约完成后，shape为\(m, 1\)。

由于ReduceSum接口可能由多条指令组合实现，通常来说，数据量较大，循环次数较多的场景，二分累加方案性能 \> ReduceRepeat单指令操作性能 \> ReduceSum接口性能。而小数据量或者特殊shape下的场景，需要拆分开来，依据指令执行时间和指令执行数目等条件，具体问题具体分析。

下文给出了二分累加方案和归约类指令方案的核心代码片段和性能数据对比。完整样例请参考[ReduceCustom](../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/reduce)。

【性能数据】

输入shape为30000，数据类型为float时，如下示例的性能数据对比如下，数据单位为cycle，通过GetSystemCycle接口获取。

| 二分累加方案 | ReduceRepeat单指令操作 |
| :--- | :--- |
| 172 | 242 |

[二分累加方案代码示例](#basic_reduce_example_0)。

[ReduceRepeat单指令操作代码示例](#basic_reduce_example_1)。

### ReduceDataBlock和ReduceRepeat归约方案对比

进一步测试分析可知，ReduceDataBlock单指令的执行效率优于ReduceRepeat，因此，根据不同的shape，通过不同的指令组合，可以达到更佳的执行性能。

例如数据类型为float，shape大小为256的数据，可以通过如下三种方式得到归约结果：

- 使用两次ReduceRepeat；
- 使用三次ReduceDataBlock；
- 一次ReduceDataBlock操作加一次ReduceRepeat操作。

通过分析单指令性能数据（开发者可以自行测试）可知：一次ReduceDataBlock操作加一次ReduceRepeat操作性能优于两次ReduceRepeat，同时也优于三次ReduceDataBlock的方案。

下文给出了上面三种方式的核心代码片段和性能数据对比。完整样例请参考[ReduceCustom](../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/reduce)。

【性能数据】

输入shape为256，数据类型为float。如下示例的性能数据如下：

**表1**  两次ReduceRepeat、三次ReduceDataBlock、一次ReduceDataBlock加一次ReduceRepeat，三种归约操作的性能数据（循环100次的时间总和）

| 两次ReduceRepeat | 三次ReduceDataBlock | 一次ReduceDataBlock加一次ReduceRepeat |
| :--- | :--- | :--- |
| 13us | 13.94us | 8.44us |

[两次ReduceRepeat操作代码示例](#basic_reduce_example_2)。

[三次ReduceDataBlock操作代码示例](#basic_reduce_example_3)。

[ReduceDataBlock + ReduceRepeat操作代码示例](#basic_reduce_example_4)。

## 不同API下的实现<a id="different_api_implementations"></a>

<!-- npu="950" id50 -->

> [!NOTE] 说明
> C API实现部分仅适用于Ascend 950PR&950DT系列产品。

### C API

#### 30000个float的二分累加与分层归约

下面对30000个`float`元素分别采用二分累加和分层归约。输入UB按32768个元素分配，VF先将末尾2768个元素清零，再执行9个二分阶段或3个分层阶段；每种方案调用一次VF。Kernel计算各阶段的长度、分块数和偏移，并通过标量参数传入VF。

分层归约的每个阶段共用一个非对齐写回缓存，在整块和尾块写入完成后统一收尾，并通过屏障保证下一阶段读取到结果。`src`执行过程中会被覆盖，分别运行两种方案时需重新搬入相同输入。`dst`至少预留8个`float`，`src`和`dst`互不重叠且起始地址32字节对齐；调用前等待GM到UB搬入完成，搬出结果前等待VF完成。本节已有性能数据对应Basic API实现，C API示例不引用该性能结果。

```cpp
#include "c_api/asc_simd.h"
__simd_callee__ inline void pad_long_input_c(
    __ubuf__ float* padding_start, uint32_t one_repeat_size, uint16_t padding_blocks,
    uint32_t padding_tail, uint32_t padding_tail_offset, uint32_t padding_count)
{
    vector_float zero;
    asc_duplicate_scalar(zero, 0.0f);
    vector_store_unalign padding;
    // 由同一个writer写入43个完整VL和16个尾元素，再统一收尾。
    for (uint16_t i = 0; i < padding_blocks; ++i) {
        asc_storeunalign(padding_start + uint32_t(i) * one_repeat_size, padding, zero, one_repeat_size);
    }
    asc_storeunalign(padding_start + padding_tail_offset, padding, zero, padding_tail);
    asc_storeunalign_post(padding_start, padding, padding_count);
    asc_mem_bar(VST_VLD);
}

__simd_callee__ inline void reduce_binary_stage_c(
    __ubuf__ float* src, uint32_t one_repeat_size, uint32_t right_offset, uint16_t blocks, vector_bool all)
{
    __ubuf__ float* right_start = src + right_offset;
    for (uint16_t block = 0; block < blocks; ++block) {
        const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
        vector_float left, right, sum;
        asc_loadalign(left, src, addr);
        asc_loadalign(right, right_start, addr);
        asc_add(sum, left, right, all);
        asc_storealign(src, sum, addr, all);
    }
    asc_mem_bar(VST_VLD);
}

__simd_callee__ inline vector_float reduce_hierarchical_stage_c(
    __ubuf__ float* src, uint32_t one_repeat_size, uint16_t full_blocks, uint32_t tail_count,
    uint32_t tail_offset, uint16_t has_tail, uint16_t output_count, vector_bool all)
{
    vector_store_unalign partial;
    vector_float result;
    for (uint16_t block = 0; block < full_blocks; ++block) {
        const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
        vector_float value;
        asc_loadalign(value, src, addr);
        asc_reduce_sum(result, value, all);
        asc_storeunalign(src + block, partial, result, 1);
    }
    for (uint16_t block = 0; block < has_tail; ++block) {
        uint32_t remaining = tail_count;
        const auto tail_mask = asc_update_mask_b32(remaining);
        vector_float value;
        asc_loadalign(value, src + tail_offset);
        asc_reduce_sum(result, value, tail_mask);
        asc_storeunalign(src + full_blocks, partial, result, 1);
    }
    // 所有完整块及可选尾块共用一个writer，阶段末只收尾一次。
    asc_storeunalign_post(src, partial, output_count);
    asc_mem_bar(VST_VLD);
    return result;
}

__simd_vf__ inline void reduce_long_binary_c(
    __ubuf__ float* src, __ubuf__ float* dst, __ubuf__ float* padding_start, uint32_t one_repeat_size,
    uint16_t padding_blocks, uint32_t padding_tail, uint32_t padding_tail_offset, uint32_t padding_count,
    uint32_t right0, uint16_t blocks0, uint32_t right1, uint16_t blocks1,
    uint32_t right2, uint16_t blocks2, uint32_t right3, uint16_t blocks3,
    uint32_t right4, uint16_t blocks4, uint32_t right5, uint16_t blocks5,
    uint32_t right6, uint16_t blocks6, uint32_t right7, uint16_t blocks7,
    uint32_t right8, uint16_t blocks8)
{
    pad_long_input_c(padding_start, one_repeat_size, padding_blocks, padding_tail, padding_tail_offset, padding_count);
    const auto all = asc_create_mask_b32(PAT_ALL);
    // 在同一个VF中依次执行9个原地二分阶段。
    reduce_binary_stage_c(src, one_repeat_size, right0, blocks0, all);
    reduce_binary_stage_c(src, one_repeat_size, right1, blocks1, all);
    reduce_binary_stage_c(src, one_repeat_size, right2, blocks2, all);
    reduce_binary_stage_c(src, one_repeat_size, right3, blocks3, all);
    reduce_binary_stage_c(src, one_repeat_size, right4, blocks4, all);
    reduce_binary_stage_c(src, one_repeat_size, right5, blocks5, all);
    reduce_binary_stage_c(src, one_repeat_size, right6, blocks6, all);
    reduce_binary_stage_c(src, one_repeat_size, right7, blocks7, all);
    reduce_binary_stage_c(src, one_repeat_size, right8, blocks8, all);
    vector_float value, result;
    asc_loadalign(value, src);
    asc_reduce_sum(result, value, all);
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}

__simd_vf__ inline void reduce_long_hierarchical_c(
    __ubuf__ float* src, __ubuf__ float* dst, __ubuf__ float* padding_start, uint32_t one_repeat_size,
    uint16_t padding_blocks, uint32_t padding_tail, uint32_t padding_tail_offset, uint32_t padding_count,
    uint16_t full0, uint32_t tail0, uint32_t offset0, uint16_t has_tail0, uint16_t outputs0,
    uint16_t full1, uint32_t tail1, uint32_t offset1, uint16_t has_tail1, uint16_t outputs1,
    uint16_t full2, uint32_t tail2, uint32_t offset2, uint16_t has_tail2, uint16_t outputs2)
{
    const auto all = asc_create_mask_b32(PAT_ALL);
    pad_long_input_c(padding_start, one_repeat_size, padding_blocks, padding_tail, padding_tail_offset, padding_count);
    // 32768 -> 512 -> 8 -> 1；每阶段独立维护writer、一次收尾和屏障。
    vector_float result = reduce_hierarchical_stage_c(
        src, one_repeat_size, full0, tail0, offset0, has_tail0, outputs0, all);
    result = reduce_hierarchical_stage_c(
        src, one_repeat_size, full1, tail1, offset1, has_tail1, outputs1, all);
    result = reduce_hierarchical_stage_c(
        src, one_repeat_size, full2, tail2, offset2, has_tail2, outputs2, all);
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}

// 保存各归约阶段的分块参数。
struct long_reduce_stage_c {
    uint32_t length;
    uint16_t blocks;
    uint16_t full_blocks;
    uint32_t tail_count;
    uint32_t tail_offset;
    uint16_t has_tail;
};

template <bool binary>
__aicore__ inline void call_reduce_long_c(__ubuf__ float* src, __ubuf__ float* dst)
{
    constexpr uint32_t input_length = 30000;
    constexpr uint32_t padded_length = 32768;
    constexpr uint32_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    constexpr uint32_t padding_count = padded_length - input_length;
    constexpr uint32_t padding_blocks_wide = padding_count / one_repeat_size;
    const uint16_t padding_blocks = static_cast<uint16_t>(padding_blocks_wide);
    constexpr uint32_t padding_tail = padding_count % one_repeat_size; // 本例固定为16。
    constexpr uint32_t padding_tail_offset = padding_count - padding_tail;
    constexpr uint16_t stages = binary ? 9 : 3;
    long_reduce_stage_c plan[stages];
    uint32_t length = binary ? padded_length / 2 : padded_length;
    for (uint16_t stage = 0; stage < stages; ++stage) {
        const uint32_t full_blocks = length / one_repeat_size;
        const uint32_t tail_count = length % one_repeat_size;
        const uint32_t tail_offset = length - tail_count;
        const uint16_t has_tail = (tail_count != 0);
        uint32_t blocks = full_blocks;
        if constexpr (!binary) {
            blocks += (length % one_repeat_size != 0);
        }
        plan[stage] = {length, static_cast<uint16_t>(blocks), static_cast<uint16_t>(full_blocks),
                       tail_count, tail_offset, has_tail};
        length = binary ? length / 2 : blocks;
    }
    if constexpr (binary) {
        asc_vf_call<reduce_long_binary_c>(
            src, dst, src + input_length, one_repeat_size, padding_blocks, padding_tail, padding_tail_offset, padding_count,
            plan[0].length, plan[0].blocks, plan[1].length, plan[1].blocks,
            plan[2].length, plan[2].blocks, plan[3].length, plan[3].blocks,
            plan[4].length, plan[4].blocks, plan[5].length, plan[5].blocks,
            plan[6].length, plan[6].blocks, plan[7].length, plan[7].blocks,
            plan[8].length, plan[8].blocks);
    } else {
        asc_vf_call<reduce_long_hierarchical_c>(
            src, dst, src + input_length, one_repeat_size, padding_blocks, padding_tail, padding_tail_offset, padding_count,
            plan[0].full_blocks, plan[0].tail_count, plan[0].tail_offset, plan[0].has_tail, plan[0].blocks,
            plan[1].full_blocks, plan[1].tail_count, plan[1].tail_offset, plan[1].has_tail, plan[1].blocks,
            plan[2].full_blocks, plan[2].tail_count, plan[2].tail_offset, plan[2].has_tail, plan[2].blocks);
    }
}
// 二分累加方案：call_reduce_long_c<true>(src, dst)。
// 分层归约方案：call_reduce_long_c<false>(src, dst)。
```

#### 256个float的归约组合

以下对比先二分累加再整寄存器归约、分层整寄存器归约，以及先按32B块归约再合并的写法。四个64元素寄存器覆盖一行，归约结果写入32B对齐输出的首元素。浮点求和顺序不同可能产生舍入差异。

```cpp
#include "c_api/asc_simd.h"
template <int Mode>
__simd_vf__ inline void reduce_row_c(__ubuf__ float* src, __ubuf__ float* dst)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    vector_float a, b, c, d, result;
    asc_loadalign(a, src);
    asc_loadalign(b, src + 64);
    asc_loadalign(c, src + 128);
    asc_loadalign(d, src + 192);
    if constexpr (Mode == 0) {
        asc_add(a, a, c, mask);
        asc_add(b, b, d, mask);
        asc_add(a, a, b, mask);
        asc_reduce_sum(result, a, mask);
    } else {
        if constexpr (Mode == 1) {
            asc_reduce_sum(a, a, mask);
            asc_reduce_sum(b, b, mask);
            asc_reduce_sum(c, c, mask);
            asc_reduce_sum(d, d, mask);
        } else {
            asc_reduce_sum_datablock(a, a, mask);
            asc_reduce_sum_datablock(b, b, mask);
            asc_reduce_sum_datablock(c, c, mask);
            asc_reduce_sum_datablock(d, d, mask);
        }
        asc_add(a, a, b, mask);
        asc_add(c, c, d, mask);
        asc_add(result, a, c, mask);
        if constexpr (Mode == 2) {
            asc_reduce_sum(result, result, asc_create_mask_b32(PAT_VL8));
        }
    }
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}
```

三次块内归约与“块内归约后整寄存器归约”的对照如下，分别选择 `three_stages=true` 和 `three_stages=false`。tmp为独立、32B对齐且至少64个float的UB临时区，前32个元素存放第一层部分和，其余空间保障完整寄存器读取合法。

```cpp
template <bool three_stages>
__simd_vf__ inline void block_stages_c(
    __ubuf__ float* src, __ubuf__ float* dst, __ubuf__ float* tmp,
    uint32_t one_repeat_size, uint32_t partial_stride, uint16_t repeats)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    const auto partial_mask = asc_create_mask_b32(PAT_VL8);
    for (uint16_t i = 0; i < repeats; ++i) {
        const addr_reg src_addr = asc_update_addr_reg_b32(one_repeat_size);
        const addr_reg tmp_addr = asc_update_addr_reg_b32(partial_stride);
        vector_float v, part;
        asc_loadalign(v, src, src_addr);
        asc_reduce_sum_datablock(part, v, mask);
        asc_storealign(tmp, part, tmp_addr, partial_mask);
    }
    asc_mem_bar(VST_VLD);
    vector_float partial, result;
    asc_loadalign(partial, tmp);
    if constexpr (three_stages) {
        asc_reduce_sum_datablock(result, partial, asc_create_mask_b32(PAT_VL32));
        asc_reduce_sum_datablock(result, result, asc_create_mask_b32(PAT_VL4));
    } else {
        asc_reduce_sum(result, partial, asc_create_mask_b32(PAT_VL32));
    }
    asc_storealign(dst, result, asc_create_mask_b32(PAT_VL1));
}

template <bool three_stages>
__aicore__ inline void call_block_stages_c(__ubuf__ float* src, __ubuf__ float* dst, __ubuf__ float* tmp)
{
    constexpr uint32_t length = 256;
    const uint32_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    constexpr uint32_t partial_stride = one_repeat_size / (32 / sizeof(float));
    constexpr uint16_t repeats = length / one_repeat_size;
    asc_vf_call<block_stages_c<three_stages>>(src, dst, tmp, one_repeat_size, partial_stride, repeats);
}
```

<!-- end id50 -->

### Basic API

【二分累加方案】<a id="basic_reduce_example_0"></a>

```cpp
__aicore__ inline void BinaryReduceSumImpl(
    const AscendC::LocalTensor<float>& dst, const AscendC::LocalTensor<float>& src, const uint32_t bsLength,
    const uint32_t hLength)
{
    // src为二维数据，shape为(bsLength, hLength)，dst的shape为(bsLength,1)
    AscendC::BinaryRepeatParams binaryParams;
    AscendC::UnaryRepeatParams unaryParams;
    AscendC::SetMaskCount();
    for (uint32_t i = 0; i < bsLength; i++) {
        AscendC::LocalTensor<float> srcTmp = src[i * hLength];
        AscendC::LocalTensor<float> dstTmp = dst[i * hLength];
        uint32_t totalNum = hLength;
        while (totalNum > ONE_REPEAT_FLOAT_SIZE) {
            uint32_t halfNum = (totalNum / 2) / 8 * 8;
            uint32_t tailNum = totalNum - 2 * halfNum;
            AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, halfNum);
            AscendC::Add<float, false>(dstTmp, srcTmp, srcTmp[halfNum], AscendC::MASK_PLACEHOLDER, 1, binaryParams);
            if (tailNum != 0) {
                AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, tailNum);
                AscendC::Add<float, false>(dstTmp, dstTmp, srcTmp[2 * halfNum], AscendC::MASK_PLACEHOLDER, 1,
                    binaryParams);
            }
            totalNum = halfNum;
            srcTmp = dstTmp;
        }
        AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, totalNum);
        AscendC::ReduceRepeat<AscendC::ReduceType::SUM, float, float, false>(
            dstTmp, srcTmp, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
    }
    AscendC::ResetMask();
    AscendC::SetMaskNorm();
}
```

【ReduceRepeat单指令操作】<a id="basic_reduce_example_1"></a>

```cpp
__aicore__ inline void ReduceRepeatSumImpl(
    const AscendC::LocalTensor<float>& dst, const AscendC::LocalTensor<float>& src, const uint32_t bsLength,
    const uint32_t hLength)
{
    // src为二维数据，shape为(bsLength, hLength)，dst的shape为(bsLength,1)
    AscendC::SetMaskCount();
    for (uint32_t i = 0; i < bsLength; i++) {
        uint32_t totalNum = hLength;
        AscendC::LocalTensor<float> srcTmp = src[i * hLength];
        AscendC::LocalTensor<float> dstTmp = dst[i * hLength];
        while (totalNum > 1) {
            AscendC::SetVectorMask<uint8_t, AscendC::MaskMode::COUNTER>(0, totalNum);
            AscendC::ReduceRepeat<AscendC::ReduceType::SUM, float, float, false>(
                dstTmp, srcTmp, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE,
                DEFAULT_REP_STRIDE);
            totalNum = AscendC::DivCeil(totalNum, ONE_REPEAT_FLOAT_SIZE);
            srcTmp = dstTmp;
        }
    }
    AscendC::ResetMask();
    AscendC::SetMaskNorm();
}
```

【两次ReduceRepeat操作】<a id="basic_reduce_example_2"></a>

```cpp
...
pipe.InitBuffer(calcBuf, totalLength * sizeof(DTYPE));
AscendC::LocalTensor<DTYPE> tempTensor1 = calcBuf.Get<DTYPE>();
const uint32_t repeatNum = (totalLength * sizeof(DTYPE) + REP_LEN - 1) / REP_LEN;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE>(0, totalLength);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(
    tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE>(0, repeatNum);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(
    zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```

【三次ReduceDataBlock操作】<a id="basic_reduce_example_3"></a>

```cpp
...
static constexpr uint32_t BLK_LEN = 32;
TBuf<TPosition::VECCALC> calcBuf;
constexpr uint32_t c0Count = BLK_LEN / sizeof(DTYPE_X);
const uint32_t blockNum0 = (totalLength + c0Count - 1) / c0Count;
const uint32_t blockNum1 = (blockNum0 + c0Count - 1) / c0Count;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE_X>(0, totalLength);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(
    tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE_X>(0, blockNum0);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(
    tempTensor1, tempTensor1, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE_X>(0, blockNum1);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE_X, DTYPE_X, false>(
    zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```

【ReduceDataBlock + ReduceRepeat操作】<a id="basic_reduce_example_4"></a>

```cpp
...
pipe.InitBuffer(calcBuf, totalLength * sizeof(DTYPE));
AscendC::LocalTensor<DTYPE> tempTensor1 = calcBuf.Get<DTYPE>();
constexpr uint32_t c0Count = BLK_LEN / sizeof(DTYPE);
const uint32_t blockNum0 = (totalLength + c0Count - 1) / c0Count;
AscendC::SetMaskCount();
AscendC::SetVectorMask<DTYPE>(0, totalLength);
AscendC::ReduceDataBlock<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(
    tempTensor1, xLocal, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetVectorMask<DTYPE>(0, blockNum0);
AscendC::ReduceRepeat<AscendC::ReduceType::SUM, DTYPE, DTYPE, false>(
    zLocal, tempTensor1, AscendC::MASK_PLACEHOLDER, 1, DEFAULT_BLK_STRIDE, DEFAULT_BLK_STRIDE, DEFAULT_REP_STRIDE);
AscendC::PipeBarrier<PIPE_V>();
AscendC::SetMaskNorm();
...
```
