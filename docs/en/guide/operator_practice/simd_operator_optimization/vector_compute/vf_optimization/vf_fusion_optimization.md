# VF Fusion Optimization

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:19:42.376Z pushedAt=2026-12-29T02:20:27.171Z nl=2 -->

[Priority] High

## Optimization Principle

VF Fusion fuses multiple VF functions in the code into one VF function, effectively improving performance. VF fusion is an optimization feature. VF automatic fusion uses the Loop Fuse algorithm to convert VFs into loop form, then fuses VFs that are control-flow-equivalent, and finally restores the VFs. The compiler first performs a legality check before fusion to determine whether two VFs are equivalent, whether the intermediate code on the Main side can be executed within the VF, and whether fusion produces a positive benefit (without causing parameter register overflow or making the VF code too large). If the VF fusion conditions are satisfied, the compiler automatically performs VF fusion optimization. To ensure that the execution logic and semantics of the fused VF are consistent with those before fusion, synchronization instructions are conservatively inserted between the original two VFs. The compiler also attempts to hoist and merge instructions in the fused VF to optimize the VF code. The fusion strategy is to fuse as much as possible. Users who encode in patterns that conform to the fusion legality check can increase the opportunities for VF fusion.

> [!NOTE] Note
>
> A longer VF does not necessarily mean more fusion or better performance. The positive gains of VF fusion include:
>
> - Eliminating redundant VF launch overhead;
> - Canceling redundant Load/Store instruction pairs;
> - Fusing hardware loops;
>
> When negative gains exist, the fusion condition is not met:
>
> - Registers exceed the limit, and writing data back to the Unified Buffer (UB) causes performance degradation;
> - The loop contains too many instructions with dependencies, reducing the probability of dual-issue, causing instructions in the queue to be swapped out, and lowering the Icache hit rate.

### VF Fusion Principle

VF fusion optimization can be divided into three stages: VF shallow fusion, VF deep fusion, and automatic synchronization within VF:

**VF shallow fusion**: The compiler first analyzes whether the control flows of two VFs are equivalent, and builds a Cost Model to analyze whether there is a positive benefit. If the VF fusion condition is met, the control flow outside the VF is merged into the VF, the software loop outside the VF is hardened into a hardware loop inside the VF, and then the basic capability of VF automatic fusion is enabled to fuse two VFs into one VF, providing a basis for subsequent VF deep fusion.

<img src="../../../../figures/vf_fusion.png" alt="" width="920px" height="293px">

**VF deep fusion**: VF deep fusion continues to fuse the hardware loops inside the VF, thereby reducing the startup overhead of hardware loops, greatly reducing redundant Load/Store operations, and fully reusing registers.

<img src="../../../../figures/vf_fusion_2.png" alt="" width="920px" height="250px">

**Automatic synchronization within VF**: The compiler precisely inserts necessary synchronization instructions and removes redundant synchronization instructions, greatly releasing the hardware OOO (Out of Order) capability. Users do not need to manually insert synchronization instructions, which greatly reduces the coding difficulty for users.

### VF Fusion Writing Guide

1. Automatic fusion of multiple VF functions: If multiple VF functions have control-flow-equivalent logic and all of them are [hardware loops](vf_loop_optimization.md#hardware_loop_rules), the compiler performs the VF fusion optimization feature.

   [Positive example] The VF functions DivVF and AddVF are fused by the compiler into a single VF function, and redundant Load/Store instructions are optimized.

2. Prioritize the use of consecutive computation APIs. Regular, consecutive memory access makes it easier for the compiler to analyze the control flow and data dependency of the two computation phases.

   [Negative example] When the high-dimensional tiling pattern of the Basic API is used to implement Add and Mul separately, it is difficult for the compiler to determine whether to fuse them.

   [Positive example] The two phases traverse consecutive data in the same order, performing addition first and then multiplication on the intermediate result, which facilitates automatic fusion.

## Implementation Under Different APIs

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to Ascend 950PR&950DT products.

### C API

Automatic fusion is enabled by using `--cce-simd-vf-fusion=true`. The following examples retain independent VF calls: the divide-then-add example computes `1/x + 1`, and the add-then-multiply example computes `(x+x)*x`. In the negative example of the latter, the second phase traverses the same blocks in reverse order, whereas the positive example uses the same traversal order. Each block contains 64 floats. The inputs and intermediate results are separate UB regions aligned to 32B, and the division input must be non-zero. Whether fusion is performed should be checked in the compilation output.

```cpp
#include "c_api/asc_simd.h"
__simd_vf__ inline void DivC(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        uint32_t offset = i * 64;
        vector_float a; asc_loadalign(a, x + offset);
        vector_float v, one; asc_duplicate_scalar(one, 1.0f); asc_div(v, one, a, mask);
        asc_storealign(y + offset, v, mask);
    }
}

__simd_vf__ inline void AddC(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        uint32_t offset = i * 64;
        vector_float a; asc_loadalign(a, x + offset);
        vector_float v; asc_add_scalar(v, a, 1.0f, mask);
        asc_storealign(y + offset, v, mask);
    }
}

__simd_vf__ inline void DoubleC(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        uint32_t offset = i * 64;
        vector_float a; asc_loadalign(a, x + offset);
        vector_float v; asc_add(v, a, a, mask);
        asc_storealign(y + offset, v, mask);
    }
}

template <bool Reverse>
__simd_vf__ inline void MulC(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < blocks; ++i) {
        uint32_t offset = (Reverse ? blocks - 1 - i : i) * 64;
        vector_float a; asc_loadalign(a, x + offset);
        vector_float b; asc_loadalign(b, y + offset);
        vector_float v; asc_mul(v, a, b, mask);
        asc_storealign(y + offset, v, mask);
    }
}

template <bool Reverse>
__aicore__ inline void FusionC(__ubuf__ float* x, __ubuf__ float* y, uint16_t blocks, bool reciprocal)
{
    if (reciprocal) {
        asc_vf_call<DivC>(x, y, blocks);
        asc_vf_call<AddC>(y, y, blocks);
    } else {
        asc_vf_call<DoubleC>(x, y, blocks);
        asc_vf_call<MulC<Reverse>>(x, y, blocks);
    }
}
// Add-multiply negative example: FusionC<true>(x, y, blocks, false).
// Add-multiply positive example: FusionC<false>(x, y, blocks, false).
```

<!-- end id50 -->

### Basic API

[Positive example] The VF functions DivVF and AddVF are fused by the compiler into a single VF function, and redundant Load/Store instructions are optimized.

```cpp
template<typename T>
__simd_vf__ inline void DivVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint32_t repeatTime, uint32_t oneRepNum){
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::RegTensor<T> reg0, reg1, reg2;
    constexpr float num = 1.0f;
    for(uint16_t j = 0; j < repeatTime; ++j){
        mask = AscendC::Reg::UpdateMask<T>(count);
        AscendC::Reg::LoadAlign(reg0, srcAddr + j * oneRepNum);
        AscendC::Reg::Duplicate(reg1, num, mask);
        AscendC::Reg::Div(reg2, reg1, reg0, mask);
        AscendC::Reg::StoreAlign(dstAddr + j * oneRepNum, reg2, mask);
    }
}
template<typename T>
__simd_vf__ inline void AddVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t count, uint32_t repeatTime, uint32_t oneRepNum){
    AscendC::Reg::MaskReg mask;
    AscendC::Reg::RegTensor<T> srcReg;
    AscendC::Reg::RegTensor<T> dstReg;
    constexpr float num = 1.0f;
    for(uint16_t j = 0; j < repeatTime; ++j){
        mask = AscendC::Reg::UpdateMask<T>(count);
        AscendC::Reg::LoadAlign(srcReg, srcAddr + j * oneRepNum);
        AscendC::Reg::Adds(dstReg, srcReg, num, mask);
        AscendC::Reg::StoreAlign(dstAddr + j * oneRepNum, dstReg, mask);
    }
}
template<typename T>
class Kernel {
    public:
    __aicore__ inline Kernel() = default;
    __aicore__ inline void Init(__gm__ uint8_t* x, __gm__ uint8_t* y, uint32_t count, AscendC::TPipe* pipeIn){
        // ...

    }
    __aicore__ inline void CopyIn(){
        // ...
    }
    __aicore__ inline void Compute(){
        AscendC::LocalTensor<T> xLocal = inQueueX.DeQue<T>();
        AscendC::LocalTensor<T> yLocal = outQueueY.AllocTensor<T>();
        AscendC::DataCopy(yLocal, xLocal, count);
        __ubuf__ T* srcAddr = reinterpret_cast<__ubuf__ T*>(xLocal.GetPhyAddr());
        __ubuf__ T* dstAddr = reinterpret_cast<__ubuf__ T*>(yLocal.GetPhyAddr());
        constexpr uint32_t oneRepNum = 256 / sizeof(T);
        uint32_t repeatTime =  count / oneRepNum;
        DivVF(dstAddr, srcAddr, count, repeatTime, oneRepNum);
        AddVF(dstAddr, dstAddr, count, repeatTime, oneRepNum);
        outQueueY.EnQue<T>(yLocal);
    }
    __aicore__ inline void CopyOut(){
        // ...
    }
    __aicore__ inline void Process(){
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

[Negative example] When operators are written using the high-dimensional sharding mode of basic APIs, the compiler is affected by the complex computation logic when analyzing VF fusion and cannot perform VF fusion optimization on the **Add** and **Mul** APIs.

```cpp
template<typename T>
class Kernel {
    public:
    // ...
    __aicore__ inline void Compute(){
        AscendC::LocalTensor<T> xLocal = inQueueX.DeQue<T>();
        AscendC::LocalTensor<T> yLocal = outQueueY.AllocTensor<T>();
        AscendC::DataCopy(yLocal, xLocal, inner * outer);
        uint64_t mask = 128;
        AscendC::Add(yLocal, xLocal, xLocal, mask, 4, { 1, 1, 1, 8, 8, 8 });
        AscendC::Mul(yLocal, yLocal, xLocal, mask, 4, { 1, 1, 1, 8, 8, 8 });
        outQueueY.EnQue<T>(yLocal);
    }
    // ...
};
```

[Positive example] When the continuous computation mode of basic APIs is used, the compiler analyzes the Add and Mul functions, finds that they meet the VF fusion requirements, and fuses Add and Mul into a single VF function.

```cpp
template<typename T>
class Kernel {
    public:
    // ...
    __aicore__ inline void Compute(){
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
