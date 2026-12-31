# Instruction Dual-Issue Optimization

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:19:20.980Z pushedAt=2026-12-29T02:20:27.169Z nl=2 -->

## Optimization Principle

Instruction dual-issue means that the processor can issue two instructions to the execution units simultaneously within the same clock cycle. This capability requires the following two conditions to be met:

- There is no data dependency relationship between the two instructions (a dependency relationship means that the latter instruction needs to use the result produced by the former instruction).
- The hardware has sufficient execution resources.

Without changing the program logic, this mechanism improves the instruction processing efficiency of the processor per unit time, and it is one of the important foundations for implementing instruction-level parallelism.

In the [Basic API example](#basic_vloop_example), the VLoop-1 loop iterates 16 times. Because the four instructions within each loop have a data dependency, the depth of the execution queue is 64, and the instructions within the loop cannot achieve dual-issue. After the instructions are unrolled based on the loop, the concurrent execution order of the 64 instructions is shown in the following figure. LoadAlign\_0 and LoadAlign\_1 have no dependency relationship and can be executed concurrently. The position selected by the black box only indicates that these four instructions are eligible for simultaneous execution; during actual execution, two of them are selected out-of-order for execution.

**Figure 1**  Execution queue and instruction execution order    
<img src="../../../../figures/exec_order.png" alt="Execution queue and instruction execution order" width="920px" height="287px">

When writing operators, developers usually organize the code flow in the order of "load data → process computation → store results". This approach works well when register resources are sufficient, but once resources become tight, the problem is amplified. When dependency relationships arise between multiple computation instructions, these waits accumulate in the execution queue, preventing subsequent instructions from being issued in a timely manner.

When programming, developers should **ensure that the queue contains a sufficient number of concurrent instructions with no dependencies** to efficiently leverage the hardware dual-issue feature. Performance can be improved by properly splitting VF loops and manually controlling loop unrolling.

### Reasonable Splitting of VF Loops

A longer VF loop is not necessarily better, and placing all operations in a single **for** loop is not ideal. Intermediate results need to be moved to the Unified Buffer (UB) as appropriate to reduce data dependencies.

Before optimization: within the same loop, the addition of two inputs and six scalar additions are executed consecutively, and then the result is written back.

After optimization: after the addition in the first half is complete, the intermediate result is written to the UB. The second segment loop reads it again and completes the remaining additions, shortening the instruction dependency chain within each segment loop.

> [!CAUTION] Caution
> The two segment loops access the same UB address space, creating a read-after-write dependency. A store-to-load memory barrier must be set between the two segments to ensure that the second segment starts reading only after the first segment has finished writing.

### Manually Splitting Loops

If a loop contains instructions with too many dependency relationships, the queue cannot load all instructions of **for\(i = n\)** and **for\(i = n+1\)** at the same time. In this case, even if there is no dependency relationship between loops, the dual-issue feature cannot be enabled, and the instructions cannot be executed concurrently. You can manually unroll the loop, which offers two advantages: it aligns with the hardware's out-of-order execution characteristics, creating more execution opportunities for the issued instructions; and it reduces the waiting caused by register resources not being ready.

The following two unrolling methods are currently supported:

| Unrolling Method | Enabling Method | Advantage | Disadvantage |
| :-- | :-- | :-- | :-- |
| Manually unrolling the VF loop | / | &bull;Fully controllable;<br>&bull;Can handle complex loops or scenarios such as src/dst register reuse; | &bull;High code complexity; |
| Compiler automatic unrolling | #pragma unroll number (number indicates the unrolling level) | &bull;Low code complexity; | &bull;Cannot unroll when src/dst registers are reused. |

> [!NOTE] Note
>
> Loop unrolling optimizes VF performance by eliminating instruction dependencies and improving the dual-issue capability. It should be used based on the actual computation process and does not guarantee performance gains. During unrolling, if the number of registers exceeds the upper limit, performance degradation or other unexpected behavior may occur.

#### Manually Unrolling the VF loop

Merge two adjacent iterations into one round, load two groups of independent data first, and then compute and store them respectively, providing the compiler with more opportunities for parallel scheduling.

#### Compiler Automatic Unrolling

A compilation directive can be used to specify the unrolling factor, and the generated instructions can be checked to determine whether they meet expectations.

### Avoiding Exceeding the Register Limit, Causing an Increase in the Number of Dependent Instructions in the Execution Queue

In the same VF, the maximum number of data registers that the hardware can process simultaneously is 32. If this limit is exceeded, the compiler swaps data in and out and adds synchronous instructions, severely slowing down the execution efficiency of the operator.
In the same VF, the upper limit of mask register count is 8, and exceeding 8 will generate performance degradation.
In the same VF, the upper limit of address register count is 8, and exceeding 8 will generate performance degradation.
In the same VF, the upper limit of read/write registers moved into cache registers and moved out of cache registers is 4 each. If the actual usage exceeds 4 cache registers moved in or moved out, compilation will directly fail.

Optimization methods:

- Use Boolean algebra operations. For example, **!\(a && b\)** can be simplified to **!a || !b**, and **!\(a || b\)** can be simplified to **!a && !b**.
- Adjust the instruction order appropriately and equivalently to save registers.

This example determines whether two double-type data values are equal. It needs to handle two special scenarios: the NaN scenario and the scenario where +0 and -0 are equal.

After optimization: adjust the determination order of the sign bit, exponential bit, and remainder, and shorten the survival time of intermediate results.

## Implementation Under Different APIs

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

The following computation reserves 32 loops and performs six consecutive additions of 10 after the addition of two inputs: before optimization, it is completed within the same loop; after optimization, it is split into two segments, each segment performs three scalar additions, and the two segments are synchronized. The 64-bit double comparison subroutine is still reserved in the Basic API; the current C API example demonstrates loop splitting and unrolling.

```cpp
#include "c_api/asc_simd.h"
template <bool Split>
__simd_vf__ inline void DualIssueC(__ubuf__ float* x, __ubuf__ float* y, __ubuf__ float* z)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < 32; ++i) {
        vector_float a, b, v;
        asc_loadalign(a, x + i * 64); asc_loadalign(b, y + i * 64);
        asc_add(v, a, b, mask);
        asc_add_scalar(v, v, 10.0f, mask); asc_add_scalar(v, v, 10.0f, mask);
        asc_add_scalar(v, v, 10.0f, mask);
        if constexpr (!Split) {
            asc_add_scalar(v, v, 10.0f, mask); asc_add_scalar(v, v, 10.0f, mask);
            asc_add_scalar(v, v, 10.0f, mask);
        }
        asc_storealign(z + i * 64, v, mask);
    }
    if constexpr (Split) {
        asc_mem_bar(VST_VLD);
        for (uint16_t i = 0; i < 32; ++i) {
            vector_float v; asc_loadalign(v, z + i * 64);
            asc_add_scalar(v, v, 10.0f, mask); asc_add_scalar(v, v, 10.0f, mask);
            asc_add_scalar(v, v, 10.0f, mask);
            asc_storealign(z + i * 64, v, mask);
        }
    }
}
// Before optimization: asc_vf_call<DualIssueC<false>>(x, y, z).
// After optimization: asc_vf_call<DualIssueC<true>>(x, y, z).
```

The manual unrolling comparison is as follows: `Unroll=false` reserves a single iteration, and `Unroll=true` merges two adjacent iterations. For automatic unrolling, add `#pragma unroll 2` before the original loop while keeping the loop body unchanged.

```cpp
template <bool Unroll>
__simd_vf__ inline void ExpandC(__ubuf__ float* src, __ubuf__ float* dst)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    if constexpr (Unroll) {
        for (uint16_t i = 0; i < 16; ++i) {
            vector_float a, b;
            asc_loadalign(a, src + i * 128);
            asc_loadalign(b, src + i * 128 + 64);
            asc_add_scalar(a, a, 1.0f, mask); asc_add_scalar(b, b, 1.0f, mask);
            asc_storealign(dst + i * 128, a, mask);
            asc_storealign(dst + i * 128 + 64, b, mask);
        }
    } else {
        for (uint16_t i = 0; i < 32; ++i) {
            vector_float a; asc_loadalign(a, src + i * 64);
            asc_add_scalar(a, a, 1.0f, mask);
            asc_storealign(dst + i * 64, a, mask);
        }
    }
}
```

<!-- end id50 -->

### Basic API

#### VLoop Instruction Dependency Example<a id="basic_vloop_example"></a>

```cpp
for (uint16_t i = 0; i < 16; ++i) { // VLoop-1
// Loop 16 times, with 4 instructions each time
// Data dependency: Adds depends on LoadAlign, Mul depends on Adds ...
mask = AscendC::Reg::UpdateMask<T>(count);
int16_t scalar = 2;
AscendC::Reg::LoadAlign(srcReg, src0Addr + i * oneRepeatSize);
AscendC::Reg::Adds(dstReg1, srcReg, scalar , mask);
AscendC::Reg::Mul(dstReg2, dstReg1, srcReg, mask);
AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg2, mask);
}
```

Before optimization:

```cpp
for (uint16_t i = 0; i < 32; ++i) { // VLoop-1
// Data dependency: the input of each Adds depends on the result of the previous instruction
mask = AscendC::Reg::UpdateMask<T>(count);
AscendC::Reg::LoadAlign(srcReg0, src0Addr + i * oneRepeatSize);
AscendC::Reg::LoadAlign(srcReg1, src1Addr + i * oneRepeatSize);
AscendC::Reg::Add(dstReg, srcReg0, srcReg1, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
```

After optimization:

```cpp
for (uint16_t i = 0; i < 32; ++i) { // VLoop-1
mask = AscendC::Reg::UpdateMask<T>(count);
AscendC::Reg::LoadAlign(srcReg0, src0Addr + i * oneRepeatSize);
AscendC::Reg::LoadAlign(srcReg1, src1Addr + i * oneRepeatSize);
AscendC::Reg::Add(dstReg, srcReg0, srcReg1, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
// Wait for VLoop-1 to finish writing to UB, then execute the read of VLoop-2
AscendC::Reg::LocalMemBar<AscendC::Reg::MemType::VEC_STORE, AscendC::Reg::MemType::VEC_LOAD>();
for (uint16_t i = 0; i < 32; ++i) { // VLoop-2
mask = AscendC::Reg::UpdateMask<T>(count);
AscendC::Reg::LoadAlign(dstReg, dstAddr + i * oneRepeatSize);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::Adds(dstReg, dstReg, 10, mask);
AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
```

#### Manually Unrolling the VF loop

```cpp
for (uint16_t i = 0; i < 32; ++i) {
// No dependency relationship between for loops: i=0 and i=1 can be executed in parallel, but too many data-dependent instructions within the loop prevent the instruction of i=1 from being loaded into the execution queue
AscendC::Reg::LoadAlign(srcReg, srcAddr, count);
AscendC::Reg::Adds(dstReg0, srcReg, 10, mask);
AscendC::Reg::Muls(dstReg1, dstReg0, 20, mask);
... // Exceed 64 instructions that have a data dependency
AscendC::Reg::StoreAlign(dstAddr, dstReg1, count, mask);
}
```

After unrolling:

```cpp
for (uint16_t i = 0; i < 8; ++i) { // Unroll 32 by 4
AscendC::Reg::LoadAlign(srcReg0, srcAddr, count);
AscendC::Reg::LoadAlign(srcReg1, srcAddr, count);
AscendC::Reg::LoadAlign(srcReg2, srcAddr, count);
AscendC::Reg::LoadAlign(srcReg3, srcAddr, count);
AscendC::Reg::Adds(...);
AscendC::Reg::Adds(...);
AscendC::Reg::Adds(...);
AscendC::Reg::Adds(...);
AscendC::Reg::Muls(...);
AscendC::Reg::Muls(...);
AscendC::Reg::Muls(...);
AscendC::Reg::Muls(...);
...
AscendC::Reg::StoreAlign(...);
AscendC::Reg::StoreAlign(...);
AscendC::Reg::StoreAlign(...);
AscendC::Reg::StoreAlign(...);
}
```

#### Compiler Automatic Unrolling

```cpp
#pragma unroll 4
for (uint16_t i = 0; i < 32; ++i) {
AscendC::Reg::LoadAlign(srcReg, srcAddr + i * offset);
AscendC::Reg::Adds(dstReg0, srcReg, 10, mask);
AscendC::Reg::Muls(dstReg1, dstReg0, 20, mask);
AscendC::Reg::StoreAlign(dstAddr, dstReg1, i * offset, mask);
}
```

#### Avoiding Exceeding the Register Limit, Causing an Increase in the Number of Dependent Instructions in the Execution Queue

```cpp
template<typename T = Reg::DefaultType, CMPMODE mode = CMPMODE::EQ, typename RegT>
__simd_callee__ inline void CompareDoubleImpl(Reg::MaskReg &dstMask, RegT &srcReg0, RegT &srcReg1, Reg::MaskReg &mask)
{
using ActualT = typename RegT::ActualT;
static_assert(SupportType<ActualT, double, uint64_t>(), "CompareDoubleImpl only support double and uint64_t type");

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> tmpSrcReg0 = (Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo>&)srcReg0;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> tmpSrcReg1 = (Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo>&)srcReg1;

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> exponent0;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> exponent1;

Reg::ShiftRights(exponent0, tmpSrcReg0, static_cast<int16_t>(52), mask);
Reg::ShiftRights(exponent1, tmpSrcReg1, static_cast<int16_t>(52), mask);

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarExponent;
Reg::Duplicate(scalarExponent, static_cast<uint64_t>(0x7ff), mask);
Reg::And(exponent0, exponent0, scalarExponent, mask);
Reg::And(exponent1, exponent1, scalarExponent, mask);

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> mantissa0, mantissa1;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarMantissa;
Reg::Duplicate(scalarMantissa, static_cast<uint64_t>(0xfffffffffffff), mask);
Reg::And(mantissa0, tmpSrcReg0, scalarMantissa, mask);
Reg::And(mantissa1, tmpSrcReg1, scalarMantissa, mask);

Reg::MaskReg tmpMask0;
Reg::Compares(tmpMask0, exponent0, 0x7ff, mask);
Reg::Compares(dstMask, exponent1, 0x7ff, mask);
Reg::MaskAnd(dstMask, tmpMask0, dstMask, mask);
// dstMask indicates whether the exponential parts of the two double numbers are both 0x7ff; then determine whether at least one of the remainder parts of the two numbers is not 0, and save the result to tmpMask0.
// When the exponentials are both 0x7ff and at least one remainder is not 0, it indicates a NaN scenario.
Reg::MaskReg tmpMask1;
Reg::Compares<uint64_t, CMPMODE::NE>(tmpMask1, mantissa0, 0, mask);
Reg::Compares<uint64_t, CMPMODE::NE>(tmpMask0, mantissa1, 0, mask);
Reg::MaskOr(tmpMask0, tmpMask1, tmpMask0, mask);
// [Negative example] Determine the special case where the exponentials are all 1 and at least one remainder is not 0 (the result is NAN). The formula used is !(a&&b), which requires allocating one more MaskReg, namely noNaNMask, to record the intermediate result of a&&b.
Reg::MaskReg noNaNMask;
Reg::MaskAnd(noNaNMask, dstMask, tmpMask0, mask);
Reg::MaskNot(noNaNMask, noNaNMask, mask);
// Determine the special case of +0 and -0.
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> unsignedPart0, unsignedPart1;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarUnsignedPart;
Reg::Duplicate(scalarUnsignedPart, static_cast<uint64_t>(0x7fffffffffffff), mask);
Reg::And(unsignedPart0, tmpSrcReg0, scalarUnsignedPart, mask);
Reg::And(unsignedPart1, tmpSrcReg1, scalarUnsignedPart, mask);
// [Negative example] First determine whether the two unsigned numbers are 0 respectively, and then merge the two determination results through MaskAnd.
// Compared with the writing style after optimization, this writing style needs to use dstMask to additionally save the result of whether unsignedPart1 is 0, and additionally execute one MaskAnd instruction.
Reg::Compares<uint64_t, CMPMODE::EQ>(tmpMask0, unsignedPart0, 0, mask);
Reg::Compares<uint64_t, CMPMODE::EQ>(dstMask, unsignedPart1, 0, mask);
Reg::MaskAnd(tmpMask0, tmpMask0, dstMask, mask);

Reg::Compare(dstMask, tmpSrcReg0, tmpSrcReg1, mask);
Reg::MaskAnd(dstMask, dstMask, noNaNMask, mask);
Reg::MaskOr(dstMask, dstMask, tmpMask0, mask);
}
```

After optimization:

```cpp
template <typename T = Reg::DefaultType, CMPMODE mode = CMPMODE::EQ, typename RegT>
__simd_callee__ inline void CompareDoubleImpl(Reg::MaskReg &dstMask, RegT &srcReg0, RegT &srcReg1, Reg::MaskReg &mask)
{
using ActualT = typename RegT::ActualT;
static_assert(SupportType<ActualT, double, uint64_t>(), "CompareDoubleImpl only support double and uint64_t type");

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> tmpSrcReg0 = (Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo>&)srcReg0;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> tmpSrcReg1 = (Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo>&)srcReg1;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> exponent0;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> exponent1;

Reg::ShiftRights(exponent0, tmpSrcReg0, static_cast<int16_t>(52), mask);
Reg::ShiftRights(exponent1, tmpSrcReg1, static_cast<int16_t>(52), mask);
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarExponent;
Reg::Duplicate(scalarExponent, static_cast<uint64_t>(0x7ff), mask);
Reg::And(exponent0, exponent0, scalarExponent, mask);
Reg::And(exponent1, exponent1, scalarExponent, mask);

Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> mantissa0, mantissa1;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarMantissa;
Reg::Duplicate(scalarMantissa, static_cast<uint64_t>(0xfffffffffffff), mask);
Reg::And(mantissa0, tmpSrcReg0, scalarMantissa, mask);
Reg::And(mantissa1, tmpSrcReg1, scalarMantissa, mask);

Reg::MaskReg tmpMask0, tmpMask1;
Reg::Compares(tmpMask0, exponent0, 0x7ff, mask);
Reg::Compares(dstMask, exponent1, 0x7ff, tmpMask0);
Reg::MaskNot(dstMask, dstMask, mask);
Reg::Compares<uint64_t, CMPMODE::EQ>(tmpMask1, mantissa0, 0, mask);
Reg::Compares<uint64_t, CMPMODE::EQ>(tmpMask0, mantissa1, 0, tmpMask1);
// [Positive example] !(a&&b) is simplified to !a||!b, indicating that when the exponentials are not all 1 or tmpMask0 is all 0, the determination can be performed normally without needing to allocate more registers.
Reg::MaskOr(tmpMask0, tmpMask0, dstMask, mask);

Reg::Compare(dstMask, tmpSrcReg0, tmpSrcReg1, mask);
Reg::MaskAnd(dstMask, dstMask, tmpMask0, mask);
// +0 -0
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> unsignedPart0, unsignedPart1;
Reg::RegTensor<uint64_t, Reg::RegTraitNumTwo> scalarUnsignedPart;
Reg::Duplicate(scalarUnsignedPart, static_cast<uint64_t>(0x7fffffffffffff), mask);
Reg::And(unsignedPart0, tmpSrcReg0, scalarUnsignedPart, mask);
Reg::And(unsignedPart1, tmpSrcReg1, scalarUnsignedPart, mask);
// [Positive example] First determine whether unsignedPart0 is 0 and save the result to tmpMask0; then use tmpMask0 as the input mask for determining whether unsignedPart1 is 0.
// Make tmpMask1 directly represent the result of unsignedPart0 and unsignedPart1 being 0 at the same time, omitting one MaskAnd instruction compared with the negative example.
Reg::Compares<uint64_t, CMPMODE::EQ>(tmpMask0, unsignedPart0, 0, mask);
Reg::Compares<uint64_t, CMPMODE::EQ>(tmpMask1, unsignedPart1, 0, tmpMask0);
Reg::MaskOr(dstMask, dstMask, tmpMask1, mask);
}
```
