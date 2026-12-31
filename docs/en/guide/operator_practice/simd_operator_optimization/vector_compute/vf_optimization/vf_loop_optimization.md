# VF Loop Optimization

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:20:32.729Z pushedAt=2026-12-29T02:20:27.173Z nl=2 -->

## Optimization Principle

In the architecture of the Ascend 950PR&950DT products, the Vector Function (VF) is the core carrier for implementing high-performance vector computing. A VF function can contain up to four levels of nested loops, and each loop level can contain multiple serial loops. It also supports non-loop vector operations and scalar operations. VF has limited support for control structures: it supports only for loops and conditional statements, and does not support other control structures such as switch, do-while, and while-do. VF loops are optimized into hardware-level vector loops (hardware loops) as much as possible to achieve performance optimization.

When a loop in a VF function complies with the [hardware loop coding guidelines](#hardware_loop_rules), the compiler optimizes it into a hardware loop to improve overall execution performance. Otherwise, the loop logic is implemented as a software loop composed of iteration variables and condition judgment statements, and VF loop optimization cannot be enabled.

On the basis of following the hardware loop coding guidelines to ensure that loops can be optimized into hardware loops, you can further improve performance through member variable access, instruction distribution optimization, and address management optimization.

### Hardware Loop Coding Standard<a id="hardware_loop_rules"></a>

To enable the compiler to recognize and generate a Hardware Loop, the corresponding loop code must meet the hardware design requirements. The specific guidelines are as follows:

- Iteration variable type

    The iteration variables of all hardware loops in a VF must be of the uint16\_t type. Using a non-uint16_t type does not cause functional errors, but degrades performance.

- Start value and step

    The loop start value must be 0.

    The step of each iteration must be incremented by 1.

- Loop nesting depth

    A VF supports up to four levels of nested loops. Otherwise, the outermost loop is compiled into a software loop.

- C++ standard jump control flow is not allowed in a loop, such as conditional jumps including if/else, the ternary operator **?:**, **switch**, **break**, **goto**, and **continue**.

    **if/else** inside a loop in a VF hinders the generation of a hardware loop. Although the compiler tries to eliminate **if/else** as much as possible, completeness is not guaranteed. If some jump instructions in the loop cannot be optimized, the loop is compiled into a software loop composed of Aux Scalar, without functional errors.

    The **if** control flow can be replaced with **if constexpr** or **for(1)**. **if constexpr** is completed at compile time and incurs no runtime overhead, but the parameters passed in must be compile-time constants and cannot depend on runtime variables. **for(1)** can trigger the compiler's loop optimization. Under the current hardware conditions, the performance of executing a loop on the vector side is far superior to that of conditional branch divergence.

    The [tail block processing example](#basic_hardware_loop_rules) shows the tail block processing scenario. When the tail block size is not 0, hasTail is 1, and for(1) is used instead of the if(hasTail) judgment, which improves loop performance.

- Once executed, the loop count/boundary cannot be changed.
- To use the count of the outer loop as the loop boundary, move the outer loop counter to another register and then set it as the loop boundary.

- Avoid non-terminating control flow.

    If the program contains control flow that cannot terminate (such as an infinite loop or recursion without a termination condition), the compiler considers the behavior undefined, attempts to identify it during compilation, and reports a compilation error.

For a code comparison between hardware loops and software loops, see [Basic API Hardware Loop Coding Standard](#basic_hardware_loop_rules).

### Optimization of Member Variable Access Inside the Loop

Within a VF, directly accessing a member variable of a structure or class object is not recommended. Directly accessing a member variable of a structure or class object is equivalent to moving the content from the stack to a Tensor register and then accessing the content on the Tensor through an address. This operation causes VF fusion to become invalid. It is recommended that the required members be copied to local variables before entering the VF and then passed in as parameters.

### Instruction Distribution Optimization Inside the Loop

Reduce non-index-related statements within a loop. Statements in a **for** loop that are independent of the index can be moved outside the **for** loop to reduce the number of instructions.

### Address Management Optimization Inside the Loop

In a VF loop, when data movement instructions are used, the address offsets for moving data in and out must be computed, which introduces considerable scalar computation overhead. In the Ascend 950PR&950DT products, address registers are introduced to effectively optimize the compute of address offsets. When the following address register generation pattern is satisfied, the compiler has the opportunity to generate address registers, thereby eliminating the related scalar computation overhead and improving overall performance.

The address register supports addressing of up to four loop levels, as shown in the following figure.

<img src="../../../../figures/addressing.png" alt="" width="920px" height="415px">

Pattern matching is performed by the compiler by identifying aligned load and store instructions. When the code structure satisfies a specific optimization mode, the compiler will have the opportunity to perform efficient optimization, thereby achieving optimal performance gains. Conversely, if address registers are directly used to store offsets or other low-level interfaces are used, the compiler's global optimization capability may be limited.

In particular, when the four loop levels form a contiguous access scenario, address management can be simplified to a one-dimensional pattern, thereby achieving more efficient movement optimization and further improving the locality of data access and execution efficiency.

## Implementation Under Different APIs

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

Four approaches are retained: Hardware Loop coding constraints, local variable parameter passing, loop-invariant code motion, and address management. The following examples show loop-invariant code motion, changing the tail block judgment to a 0-iteration or 1-iteration loop, and continuous address access. In the NestedLoopC example, bound is set to 2; the input and output each reserve bound⁴×64 floats, and the initial address is 32-byte aligned. runtimeStep must be greater than 0, and the loop count must not overflow. In CopyTailC, tail ranges from 0 to 64, and the input still reserves the complete 64 floats. In AddressLoopC, stride is measured in float elements and is a multiple of 8, and each row reserves at least 64 floats. Structure fields should be copied to local variables before entering the VF, and then passed in as the rows, stride, and tail parameters below; object members should not be read repeatedly inside the VF.

```cpp
#include "c_api/asc_simd.h"
template <bool HardwareLoop>
__simd_vf__ inline void NestedLoopC(__ubuf__ float* src, __ubuf__ float* dst,
    uint16_t bound, uint16_t runtimeStart, uint16_t runtimeStep)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = HardwareLoop ? 0 : runtimeStart;
        i < bound; i += HardwareLoop ? 1 : runtimeStep) {
        for (uint16_t j = 0; j < bound; ++j) {
            for (uint16_t k = 0; k < bound; ++k) {
                for (uint16_t m = 0; m < bound; ++m) {
                    uint32_t offset = (((uint32_t(i) * bound + j) * bound + k) * bound + m) * 64;
                    vector_float value;
                    asc_loadalign(value, src + offset);
                    asc_storealign(dst + offset, value, mask);
                }
            }
        }
    }
}

// Reduction effective width 1 to 64; srcK is at least 64 and a multiple of 8.
// The source UB covers the complete VL of srcM rows, and the destination UB is at least srcM x 8 floats.
struct LastAxisShapeC { uint16_t k; };
struct SoftMaxTilingC { uint16_t srcM; uint16_t srcK; };
__simd_vf__ inline void ReduceRowsObjectC(__ubuf__ float* src, __ubuf__ float* dst,
    LastAxisShapeC shape, SoftMaxTilingC tiling)
{
    for (uint16_t i = 0; i < tiling.srcM; ++i) {
        uint32_t remaining = shape.k;
        auto mask = asc_update_mask_b32(remaining);
        vector_float value, result;
        asc_loadalign(value, src + i * tiling.srcK);
        asc_reduce_max(result, value, mask);
        asc_storealign(dst + i * 8, result, asc_create_mask_b32(PAT_VL1));
    }
}

__simd_vf__ inline void ReduceRowsScalarC(__ubuf__ float* src, __ubuf__ float* dst,
    uint16_t rows, uint16_t stride, uint16_t count)
{
    for (uint16_t i = 0; i < rows; ++i) {
        uint32_t remaining = count;
        auto mask = asc_update_mask_b32(remaining);
        vector_float value, result;
        asc_loadalign(value, src + uint32_t(i) * stride);
        asc_reduce_max(result, value, mask);
        asc_storealign(dst + uint32_t(i) * 8, result, asc_create_mask_b32(PAT_VL1));
    }
}

template <bool Localize>
__aicore__ inline void ReduceRowsC(__ubuf__ float* src, __ubuf__ float* dst,
    LastAxisShapeC shape, SoftMaxTilingC tiling)
{
    if constexpr (Localize) {
        uint16_t rows = tiling.srcM;
        uint16_t stride = tiling.srcK;
        uint16_t count = shape.k;
        asc_vf_call<ReduceRowsScalarC>(src, dst, rows, stride, count);
    } else {
        asc_vf_call<ReduceRowsObjectC>(src, dst, shape, tiling);
    }
}

template <bool Hoist>
__simd_vf__ inline void FillRowsC(__ubuf__ float* dst, float value, uint16_t rows, uint32_t stride)
{
    vector_float v;
    auto mask = asc_create_mask_b32(PAT_ALL);
    if constexpr (Hoist) { asc_duplicate_scalar(v, value); }
    for (uint16_t i = 0; i < rows; ++i) {
        if constexpr (!Hoist) { asc_duplicate_scalar(v, value); }
        asc_storealign(dst + i * stride, v, mask);
    }
}
template <bool UseLoop>
__simd_vf__ inline void CopyTailC(__ubuf__ float* src, __ubuf__ float* dst, uint32_t tail)
{
    uint16_t hasTail = !!tail;
    if constexpr (UseLoop) {
        for (uint16_t i = 0; i < hasTail; ++i) {
            vector_float v; auto mask = asc_update_mask_b32(tail);
            asc_loadalign(v, src); asc_storealign(dst, v, mask);
        }
    } else {
        if (hasTail) {
            vector_float v; auto mask = asc_update_mask_b32(tail);
            asc_loadalign(v, src); asc_storealign(dst, v, mask);
        }
    }
}
__simd_vf__ inline void AddressLoopC(__ubuf__ float* src, __ubuf__ float* dst, uint16_t rows, uint32_t stride)
{
    auto mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < rows; ++i) {
        vector_float v; asc_loadalign(v, src + i * stride);
        asc_storealign(dst + i * stride, v, mask);
    }
}
// [Negative example] Call NestedLoopC<false>(src, dst, bound, 0, 1), ReduceRowsC<false>,
//          FillRowsC<false>, CopyTailC<false>.
// [Positive example] Call NestedLoopC<true>(src, dst, bound, 0, 1), ReduceRowsC<true>,
//          FillRowsC<true>, CopyTailC<true>, AddressLoopC.
```

<!-- end id50 -->

### Basic API

#### Hardware Loop Coding Standard<a id="basic_hardware_loop_rules"></a>

```cpp
// [Negative example] Use an if statement
uint16_t tailK = srcK % floatRepSize;
uint16_t hasTail = 0;
// Use !!tailK to judge whether a tail block is generated. If the remainder of srcK % floatRepSize is 0, the bool value corresponding to hasTail is 0 (false); otherwise, it is 1 (true).
hasTail = !!tailK;
if(hasTail){
  // Tail block processing content
}
```

```cpp
// [Positive example] Use for(1) to replace the if judgment statement
uint16_t tailK = srcK % floatRepSize;
uint16_t hasTail = 0;
hasTail = !!tailK;
for (uint16_t i = 0; i < hasTail; i++) {
  // Tail block processing content
}
```

```cpp
// [Positive example] Optimized by the compiler into a Hardware Loop
// Nested loop
for (uint16_t i = 0; i < LoopBound; i++) {
for (uint16_t j = 0; j < LoopBound; j++) {
    for (uint16_t k = 0; k < LoopBound; k++) {
        for (uint16_t m = 0; m < LoopBound; m++) {
          // ...
        }
     }
 }
}
```

```cpp
// [Negative example] Cannot be optimized by the compiler and forms a Software Loop
for (uint16_t i = 0; i < LoopBound; i++) {     // Software Loop, the loop contains an if judgment
if(cond){
    ...
}
}

for (uint16_t i = 2; i < LoopBound*3; i+=2){  // Software Loop, the loop initial value is not 0 and the loop step size is not 1
...
}
```

#### Optimization of Member Variable Access Inside the Loop

```cpp
// [Negative example] Directly read the member variable of a structure or class object
__aicore__ inline void SoftMaxGenericNDImpVF(__ubuf__ float* dstAddr, __ubuf__ float* sumAddr, __ubuf__ float* maxAddr,
__ubuf__ float* srcAddr, __ubuf__ float* workAddr, const LastAxisShapeND originalSrcShape, const SoftMaxTiling tiling)
{
for (uint16_t i = 0; i < (uint16_t)tiling.srcM; i++) {
    AscendC::ReduceMax(maxAddr + i * FLOAT_NUM_PER_BLK, srcAddr + i * tiling.srcK, workAddr, (uint16_t)originalSrcShape.k);
}
}
```

```cpp
// [Positive example] Pass the member variable of a structure or class object accessed in the VF through a local variable
__aicore__ inline void SoftMaxGenericNDImpVF(__ubuf__ float* dstAddr, __ubuf__ float* sumAddr, __ubuf__ float* maxAddr,
__ubuf__ float* srcAddr, __ubuf__ float* workAddr, const LastAxisShapeND originalSrcShape, const SoftMaxTiling tiling)
{
uint16_t srcK = tiling.srcK;
uint16_t srcM = tiling.srcM;
uint16_t reduceK = FLOAT_NUM_PER_BLK;
uint16_t originK = (uint16_t)originalSrcShape.k;
for (uint16_t i = 0; i < srcM; i++) {
    AscendC::ReduceMax(maxAddr + i * reduceK, srcAddr + i * srcK, workAddr, originK);
}
}
```

#### Instruction Distribution Optimization Inside the Loop

```cpp
// [Negative example] The Duplicate statement is placed inside the for loop and executes once in each loop iteration
template<typename T>
__simd_vf__ inline void DuplicateVF(__ubuf__ T* dstAddr, T scalarValue, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
AscendC::Reg::RegTensor<T> dstReg;
AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
for (uint16_t i = 0; i < repeatTimes; i++) {
    AscendC::Reg::Duplicate(dstReg, scalarValue);
    AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
}
```

```cpp
// [Positive example] Duplicate is placed outside the for loop and executes only once, effectively reducing the number of instructions
template<typename T>
__simd_vf__ inline void DuplicateVF(__ubuf__ T* dstAddr, T scalarValue, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
AscendC::Reg::RegTensor<T> dstReg;
AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
AscendC::Reg::Duplicate(dstReg, scalarValue);
for (uint16_t i = 0; i < repeatTimes; i++) {
    AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
}
```

#### Address Management Optimization Inside the Loop

```cpp
for(uint16_t i = 0;i < extent1; i++){
for(uint16_t j = 0;j < extent2; j++){
    for(uint16_t k = 0;k < extent3; k++){
        for(uint16_t m = 0;m < extent4; m++){
           AscendC::Reg::LoadAlign(srcReg, srcAddr + i * const1 + j * const2 + k * const3 + m * const4);
        }
    }
}
}
```

```cpp
AscendC::Reg::AddrReg aReg;
for(uint16_t i = 0;i < extent1; i++){
for(uint16_t j = 0;j < extent2; j++){
    for(uint16_t k = 0;k < extent3; k++){
        for(uint16_t m = 0;m < extent4; m++){
            aReg = AscendC::Reg::CreateAddrReg<T>(i, const1, j, const2, k, const3, m, const4);
            AscendC::Reg::LoadAlign(srcReg, srcAddr, aReg);
        }
    }
}
}
```

```cpp
// Enable vector address generation instruction optimization.
__simd_vf__ inline void ComputeModeVF(__ubuf__ T* dstAddr, __ubuf__ T* srcAddr, uint32_t oneRepeatSize, uint16_t repeatTimes)
{
AscendC::Reg::RegTensor<T> dstReg;
AscendC::Reg::MaskReg mask = AscendC::Reg::CreateMask<T>();
for (uint16_t i = 0; i < repeatTimes; ++i) {
    AscendC::Reg::LoadAlign(dstReg, srcAddr + i * oneRepeatSize);
    AscendC::Reg::StoreAlign(dstAddr + i * oneRepeatSize, dstReg, mask);
}
}
```
