# VF融合优化

【优先级】高

## 优化原理

VF融合是将代码中多个VF函数融合成一个VF函数，有效提升性能。VF融合特性是优化特性，VF自动融合会借助Loop Fuse算法，将VF转换成Loop形态，然后将控制流等价（Control-Flow-Equivalent）的VF进行融合，最后将VF进行还原。编译器首先会做融合前的合法性检查，判断两个VF是否等价，Main侧中间代码是否能在VF内执行以及融合后是否可产生正收益（不会引起传参寄存器溢出、VF代码不会过大）等，如果满足VF融合条件，编译器会自动执行VF融合优化，为保证融合后的VF执行逻辑与语义与融合前一致，会在原来两个VF之间保守地插入同步指令，编译器还会尝试外提、合并融合后的VF中的指令，对VF代码进行优化。融合策略是能融尽融，用户按照符合融合的合法性检查的模式进行编码，可以增加VF融合的机会。

> [!NOTE] 说明
>
> VF并不是写得越长，融合得越多越好。VF融合带来的正向收益包含：
>
> - 消除冗余VF启动开销；
> - 冗余Load/Store指令对消；
> - Hardware Loop融合；
>
> 当存在负向收益，则不满足融合条件:
>
> - 寄存器超出限制，数据写回Unified Buffer（UB）引起的性能下降；
> - 循环内存在依赖关系过多的指令，指令双发几率降低，队列中指令被换出，Icache命中率降低。

### VF融合原理介绍

VF融合优化可分为三个阶段：VF浅度融合、VF深度融合和VF内自动同步：

**VF浅度融合**：编译器首先会分析两个VF的控制流是否等价，构建Cost Model分析是否有正向收益，如果满足VF融合条件，将VF外部的控制流融入到VF内，将VF外的Software Loop硬化成VF内的Hardware Loop，然后开启VF自动融合的基础能力，将两个VF融合成一个VF，为后续的VF深度融合提供基础。

<img src="../../../../figures/vf_fusion.png" alt="" width="920px" height="293px">

**VF深度融合**：VF深度融合会继续对VF内的Hardware Loop进行融合，从而减少Hardware Loop的启动开销，并且极大地减少冗余的Load/Store操作，充分复用寄存器。

<img src="../../../../figures/vf_fusion_2.png" alt="" width="920px" height="250px">

**VF内自动同步**：编译器会精准地插入必要的同步指令，删除冗余的同步指令，极大地释放了硬件OOO（Out of Order）能力。用户无需手动插入同步指令，极大地降低了用户的编码难度。

### VF融合编写指导

1. 多个VF函数自动融合：如果多个VF函数的控制流等价，且均为[Hardware Loop循环](vf_loop_optimization.md#hardware_loop_rules)，编译器会执行VF融合优化特性。

    【正例】VF函数DivVF和AddVF会被编译器融合成一个VF函数，并且能优化多余的Load/Store指令。

2. 优先使用连续计算API。规则、连续的访存使编译器更容易分析两个计算阶段的控制流和数据依赖。

    【反例】使用Basic API的高维切分模式分别实现Add和Mul，编译器难以确认能否融合。

    【正例】两阶段以相同顺序遍历连续数据，先做加法，再对中间结果做乘法，有利于自动融合。

## 不同API下的实现

<!-- npu="950" id50 -->

> [!NOTE] 说明
> C API实现部分仅适用于Ascend 950PR&950DT系列产品。

### C API

使用 `--cce-simd-vf-fusion=true` 开启自动融合。以下示例分别调用两个VF：先除后加示例计算 `1/x + 1`；先加后乘示例计算 `(x+x)*x`。后者的反例让第二阶段按逆序遍历相同的块，正例采用相同遍历顺序。每块64个float；Kernel传入每轮元素数和本次调用的整块数。输入与中间结果为分离且32B对齐的UB区域，除法输入须非零。是否融合应检查编译产物。

```cpp
#include "c_api/asc_simd.h"
__simd_vf__ inline void div_c(__ubuf__ float* x, __ubuf__ float* y, uint32_t one_repeat_size, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    vector_float one;
    asc_duplicate_scalar(one, 1.0f);
    for (uint16_t i = 0; i < blocks; ++i) {
        const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
        vector_float a;
        asc_loadalign(a, x, addr);
        vector_float v;
        asc_div(v, one, a, mask);
        asc_storealign(y, v, addr, mask);
    }
}

__simd_vf__ inline void add_c(__ubuf__ float* x, __ubuf__ float* y, uint32_t one_repeat_size, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
        vector_float a;
        asc_loadalign(a, x, addr);
        vector_float v;
        asc_add_scalar(v, a, 1.0f, mask);
        asc_storealign(y, v, addr, mask);
    }
}

__simd_vf__ inline void double_c(__ubuf__ float* x, __ubuf__ float* y, uint32_t one_repeat_size, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
        vector_float a;
        asc_loadalign(a, x, addr);
        vector_float v;
        asc_add(v, a, a, mask);
        asc_storealign(y, v, addr, mask);
    }
}

template <bool reverse>
__simd_vf__ inline void mul_c(__ubuf__ float* x, __ubuf__ float* y, uint32_t one_repeat_size, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    if constexpr (reverse) {
        // 反例：第二阶段逆序访问，两个VF的遍历顺序不一致。
        for (uint16_t i = 0; i < blocks; ++i) {
            const uint32_t offset = uint32_t(blocks - 1 - i) * one_repeat_size;
            vector_float a, b, v;
            asc_loadalign(a, x + offset);
            asc_loadalign(b, y + offset);
            asc_mul(v, a, b, mask);
            asc_storealign(y + offset, v, mask);
        }
    } else {
        for (uint16_t i = 0; i < blocks; ++i) {
            const addr_reg addr = asc_update_addr_reg_b32(one_repeat_size);
            vector_float a, b, v;
            asc_loadalign(a, x, addr);
            asc_loadalign(b, y, addr);
            asc_mul(v, a, b, mask);
            asc_storealign(y, v, addr, mask);
        }
    }
}

template <bool reverse>
__aicore__ inline void fusion_c(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks, bool reciprocal)
{
    const uint32_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    if (reciprocal) {
        asc_vf_call<div_c>(x, y, one_repeat_size, blocks);
        asc_vf_call<add_c>(y, y, one_repeat_size, blocks);
    } else {
        asc_vf_call<double_c>(x, y, one_repeat_size, blocks);
        asc_vf_call<mul_c<reverse>>(x, y, one_repeat_size, blocks);
    }
}
// 加乘反例：fusion_c<true>(x, y, blocks, false)。
// 加乘正例：fusion_c<false>(x, y, blocks, false)。
```

<!-- end id50 -->

### Basic API

【正例】VF函数DivVF和AddVF会被编译器融合成一个VF函数，并且能优化多余的Load/Store指令。

```cpp
template <typename T>
__simd_vf__ inline void DivVF(
    __ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint32_t repeatTime, uint32_t oneRepNum)
{
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::RegTensor<T> reg0, reg1, reg2;
    constexpr float num = 1.0f;
    for (uint16_t j = 0; j < repeatTime; ++j) {
        mask = AscendC::Reg::UpdateMask<T>(count);
        AscendC::Reg::LoadAlign(reg0, srcAddr + j * oneRepNum);
        AscendC::Reg::Duplicate(reg1, num, mask);
        AscendC::Reg::Div(reg2, reg1, reg0, mask);
        AscendC::Reg::StoreAlign(dstAddr + j * oneRepNum, reg2, mask);
    }
}
template <typename T>
__simd_vf__ inline void AddVF(
    __ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint32_t repeatTime, uint32_t oneRepNum)
{
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::RegTensor<T> dstReg;
    constexpr float num = 1.0f;
    for (uint16_t j = 0; j < repeatTime; ++j) {
        mask = AscendC::Reg::UpdateMask<T>(count);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + j * oneRepNum);
        AscendC::Reg::Adds(dstReg, srcReg, num, mask);
        AscendC::Reg::StoreAlign(dstAddr + j * oneRepNum, dstReg, mask);
    }
}
template <typename T>
class Kernel {
public:
    __aicore__ inline Kernel() = default;
    __aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, uint32_t count, AscendC::TPipe* pipeIn)
    {
        // ...
    }
    __aicore__ inline void CopyIn()
    {
        // ...
    }
    __aicore__ inline void Compute()
    {
        AscendC::LocalTensor<T> xLocal = inQueueX.DeQue<T>();
        AscendC::LocalTensor<T> yLocal = outQueueY.AllocTensor<T>();
        AscendC::DataCopy(yLocal, xLocal, count);
        __ubuf__ T* srcAddr = reinterpret_cast<__ubuf__ T*>(xLocal.GetPhyAddr());
        __ubuf__ T* dstAddr = reinterpret_cast<__ubuf__ T*>(yLocal.GetPhyAddr());
        constexpr uint32_t oneRepNum = 256 / sizeof(T);
        uint32_t repeatTime = count / oneRepNum;
        DivVF(dstAddr, srcAddr, count, repeatTime, oneRepNum);
        AddVF(dstAddr, dstAddr, count, repeatTime, oneRepNum);
        outQueueY.EnQue<T>(yLocal);
    }
    __aicore__ inline void CopyOut()
    {
        // ...
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        Compute();
        CopyOut();
    }

private:
    AscendC::TPipe* pipe = nullptr;
    uint32_t count;
    AscendC::GlobalTensor<T> xGm;
    AscendC::GlobalTensor<T> yGm;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> inQueueX;
    AscendC::TQue<AscendC::TPosition::VECOUT, 1> outQueueY;
};
```

【反例】使用基础API的高维切分模式编写算子，编译器在分析VF融合时受复杂的计算逻辑影响，无法对Add和Mul接口进行VF融合优化。

```cpp
template <typename T>
class Kernel {
public:
    // ...
    __aicore__ inline void Compute()
    {
        AscendC::LocalTensor<T> xLocal = inQueueX.DeQue<T>();
        AscendC::LocalTensor<T> yLocal = outQueueY.AllocTensor<T>();
        AscendC::DataCopy(yLocal, xLocal, inner * outer);
        uint64_t mask = 128;
        AscendC::Add(yLocal, xLocal, xLocal, mask, 4, {1, 1, 1, 8, 8, 8});
        AscendC::Mul(yLocal, yLocal, xLocal, mask, 4, {1, 1, 1, 8, 8, 8});
        outQueueY.EnQue<T>(yLocal);
    }
    // ...
};
```

【正例】使用基础API的连续计算模式，编译器分析Add和Mul函数后符合VF融合要求，将Add和Mul融合成一个VF函数。

```cpp
template <typename T>
class Kernel {
public:
    // ...
    __aicore__ inline void Compute()
    {
        AscendC::LocalTensor<T> xLocal = inQueueX.DeQue<T>();
        AscendC::LocalTensor<T> yLocal = outQueueY.AllocTensor<T>();
        AscendC::DataCopy(yLocal, xLocal, inner * outer);
        AscendC::Add(yLocal, xLocal, xLocal, count);
        AscendC::Mul(yLocal, yLocal, xLocal, count);
        outQueueY.EnQue<T>(yLocal);
    }
    // ...
};
```
