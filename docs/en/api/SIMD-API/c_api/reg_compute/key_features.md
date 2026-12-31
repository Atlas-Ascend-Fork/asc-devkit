# Key Features

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:16:38.863Z pushedAt=2026-12-29T08:12:46.154Z nl=2 -->

## Hardware Loop

In the Reg vector computation architecture, Vector Function (VF) is the core vehicle for implementing high-performance vector computation. A VF function can contain at most four nested loops, and each loop can contain multiple serial loops. VF loops have limited support for control structures, supporting only for loops and conditional checks, and not supporting other control structures such as switch, do-while, and while-do. When a loop in a VF function satisfies the Hardware Loop coding conventions, the compiler optimizes it into a Hardware Loop, improving overall encoding performance. Otherwise, its loop logic consists of iteration variables and conditional check statements, forming a Software Loop, and VF loop optimization cannot be enabled.

### Hardware Loop Coding Conventions

- Hardware Loop supports at most four nesting layers. Serial Hardware Loop loops are supported.
- Iteration variable type<br>The iteration variables of all loops in a VF must be of the uint16_t type.
- Start value and step<br>The loop start value begins from 0.<br>The step of each iteration must increment by 1.
- Jump instructions are not allowed within the loop, such as conditional jumps like if/else and the ternary operator ?:. if/else within a VF hinders Hardware Loop generation. Although the compiler performs if/else elimination optimization as much as possible, completeness is not guaranteed.
- Once executed, the loop count/boundary cannot be changed.
- To use the outer loop count as the loop boundary, assign the outer loop counter to a scalar and then use it as the inner loop boundary.

## Instruction Dual-Issue Optimization

For the single/dual-issue status of Reg vector computation API instructions, see [Reg Vector Computation API Instruction Single/Dual-Issue Summary](../../../appendix/reg_vector_compute_interface_instruction_single_dual_issue_summary.md).

For details on instruction dual-issue optimization performance optimization, see [Operator Practice Reference - Instruction Dual-Issue Optimization](../../../../guide/operator_practice/simd_operator_optimization/vector_compute/vf_optimization/dual_issue_optimization.md).

### Instruction Dual-Issue

Instruction dual-issue means that the processor can issue two instructions to the execution unit for processing simultaneously within the same clock cycle.

Without changing the program logic, this mechanism improves the instruction processing efficiency of the processor per unit time, and it is one of the important foundations for implementing instruction-level parallelism.

### Reasonably Splitting VF Loops

A longer VF is not necessarily better, and placing all operations in a single for loop is not recommended. Intermediate results should be moved out to the Unified Buffer (UB) as appropriate to reduce data dependency. When there are too many instructions, an Icache Miss may be triggered, and dual-issue cannot be performed even if no dependency exists between loops. When the loop contains synchronous operations, the loop can be split to hoist the synchronization and reduce the number of synchronization operations.

### Manually Controlling Loop Splitting

If a loop contains instructions with excessive dependencies, the instructions cannot execute concurrently, meaning the dual-issue feature cannot be enabled. Loop unrolling can improve instruction dual-issue capability, aligning with the hardware out-of-order execution feature, and reduce instruction waiting caused by register resources not being ready.

## VF Fusion

VF fusion combines multiple VF functions in the code into a single VF function, effectively improving performance. The VF fusion feature is a compiler optimization feature, enabled through the compilation option --cce-simd-vf-fusion=true. VF automatic fusion uses the Loop Fuse algorithm to convert VFs into loop form, then fuses control-flow-equivalent VFs, and finally restores the VFs. The compiler first performs a legality check before fusion to determine whether two VFs are equivalent, whether the Main-side intermediate code can execute within the VF, and whether fusion can produce positive benefits. If the VF fusion conditions are satisfied, the compiler automatically performs VF fusion optimization. To ensure that the execution logic and semantics of the fused VF are consistent with those before fusion, synchronization instructions are conservatively inserted between the original two VFs. The compiler also attempts to hoist and merge instructions in the fused VF to optimize the VF code. The fusion strategy is to fuse as much as possible. Users who code according to the patterns that satisfy the fusion legality check can increase the opportunities for VF fusion. Users can also refer to the fusion principles to perform fusion optimization manually.

For details on VF fusion performance optimization, see [Operator Practice Reference - VF Fusion Optimization](../../../../guide/operator_practice/simd_operator_optimization/vector_compute/vf_optimization/vf_fusion_optimization.md).

## Data Movement Optimization

The Reg vector computation C API provides multiple movement instructions as shown in the following table. Select the movement API appropriately and use its capabilities to perform optimization. For details on performance optimization in continuous non-aligned scenarios, see [operator practice reference - continuous non-aligned scenario optimization](../../../../guide/operator_practice/simd_operator_optimization/vector_compute/vf_optimization/continuous_unaligned_optimization.md).

| Scenario | C API | Description |
| :-- | :-- | :-- |
| Contiguous aligned move-in | [asc_loadalign](./load/asc_loadalign.md) | Contiguously moves data from a 32-byte-aligned UB start address into a vector data register or mask register. |
| Non-contiguous aligned move-in | [asc_loadalign](./load/asc_loadalign.md) | Non-contiguously moves multiple DataBlocks from a 32-byte-aligned UB start address. |
| Contiguous unaligned move-in | [asc_loadunalign](./load/asc_loadunalign.md) | Contiguously moves data from a non-32-byte-aligned UB start address into a vector data register. |
| Mask Register Load | [asc_loadalign](./load/asc_loadalign.md), [asc_loadalign_mask](./load/asc_loadalign_mask.md) | Contiguously moves data from UB into a mask register. |
| Scattered move-in | [asc_gather](./ub_gather/asc_gather.md) | Collects elements from UB into a vector data register based on index values. |
| DataBlock scattered move-in | [asc_gather_datablock](./ub_gather/asc_gather_datablock.md) | Collects elements from UB into a vector data register by DataBlock (32B) based on index values. |
| Contiguous aligned move-out | [asc_storealign](./store/asc_storealign.md) | Contiguously moves data from a vector data register or mask register out to a 32-byte-aligned UB address. |
| Contiguous unaligned move-out | [asc_storeunalign](./store/asc_storeunalign.md) | Contiguously moves data from a vector data register out to a non-32-byte-aligned UB address. |
| Scattered move-out | [asc_scatter](./scatter/asc_scatter.md) | Scatters elements from a vector data register to UB based on index values. |
| Inter-register movement | [asc_copy](./reg_copy/asc_copy.md) | Supports three modes: copying a vector data register to a vector data register, copying a mask register to a mask register, and copying a vector data register to a mask register. |

### Data Movement Distribution Modes

- Contiguous aligned move-in

  As shown in [half to int32_t type conversion process](#fig1), move the `half` type elements with a data amount of VL/2 at the UB address `x_addr` into `x_reg` through [asc_loadalign_unpack](./load/asc_loadalign_unpack.md), call [asc_half2int32_rd](./reg_convert/asc_half2int32.md) to convert `half` to `int32_t` and write to `y_reg`, and finally move out to the UB address `y_addr` through [asc_storealign](./store/asc_storealign.md).

  **Figure 1** half to int32_t type conversion process<a id="fig1"></a>

  ![](../../../figures/capi_half_to_int32_conversion.png "half to int32_t type conversion process")

  ```cpp
  __simd_vf__ inline void half_to_int32_vf(__ubuf__ int32_t* y_addr, __ubuf__ half* x_addr)
  {
      vector_half x_reg;
      vector_int32_t y_reg;
      uint32_t count = 64;
      vector_bool mask = asc_update_mask_b32(count);

      asc_loadalign_unpack(x_reg, x_addr);
      asc_half2int32_rd(y_reg, x_reg, mask, ASC_POSITION_EVEN);
      asc_storealign(y_addr, y_reg, mask);
  }
  ```

- Contiguous aligned move-out

  As shown in [float to int16_t type conversion process](#fig2), move the `float` type elements with a data amount of VL at the UB address `x_addr` into `x_reg` through [asc_loadalign](./load/asc_loadalign.md), call [asc_float2int16_rn](./reg_convert/asc_float2int16.md) to convert `float` to `int16_t` and write to `y_reg`, and finally move out to the UB address `y_addr` through [asc_storealign_pack](./store/asc_storealign_pack.md).

  **Figure 2** float to int16_t type conversion process<a id="fig2"></a>

  ![](../../../figures/capi_float_to_int16_conversion.png "float to int16_t type conversion process")

  ```cpp
  __simd_vf__ inline void float_to_int16_vf(__ubuf__ int16_t* y_addr, __ubuf__ float* x_addr)
  {
      vector_float x_reg;
      vector_int16_t y_reg;
      uint32_t count = 64;
      vector_bool mask = asc_update_mask_b32(count);

      asc_loadalign(x_reg, x_addr);
      asc_float2int16_rn(y_reg, x_reg, mask, ASC_POSITION_EVEN);
      asc_storealign_pack(y_addr, y_reg, mask);
  }
  ```
