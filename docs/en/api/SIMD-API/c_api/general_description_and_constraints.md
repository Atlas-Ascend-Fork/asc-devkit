# General Description and Constraints

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:36:03.781Z pushedAt=2026-12-29T08:12:46.065Z nl=2 -->

## Storage Unit Description<a name="storage-unit-description"></a>

The AI Core contains multiple levels of storage units both inside and outside. The main purposes of each storage unit are as follows:

- Global Memory (GM): Located outside the AI Core, used to store the input, output, and intermediate data shared by all cores.
- Unified Buffer (UB): Located inside the Vector Core, used to store the input, output, and temporary data of vector computation.
- L1 Buffer: Located inside the Cube Core, used to cache the input data of cube computation.
- L0A Buffer and L0B Buffer: Located inside the Cube Core, used to store the left matrix and right matrix of cube computation, respectively.
- L0C Buffer: Located inside the Cube Core, used to store the results and intermediate results of cube computation.
- BiasTable Buffer: Used to store the bias data required for cube computation.
- Fixpipe Buffer: Used to store the quantization parameters required for Fixpipe data movement.

<!-- npu="950" id1 -->
**For Ascend 950PR&950DT products:**

For the space size and alignment requirements of each storage unit, see [Storage Unit Specification](../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md#section6500173264510). If a specific C API has explicitly specified the alignment requirements for operand start addresses, the description in the specific C API prevails.

> [!NOTE] Note
>
> The total UB capacity is fixed, but the user-usable UB capacity is not a fixed value. Compilation options change the system reserved space. In SIMD and SIMT mixed programming scenarios, Data Cache space also needs to be partitioned from the UB. Users should confirm the available UB capacity based on the actual programming scenario and compilation options, and ensure that the actually used UB space does not exceed the capacity.
<!-- end id1 -->

<!-- npu="A3,910b" id2 -->
**For the following models:**
<!-- npu="A3" id3 -->
- Atlas A3 products
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2 products
<!-- end id4 -->
For the space size and alignment requirements of each storage unit, see [Storage Unit Specification](../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_2201.md#section6500173264510). If a specific C API has explicitly specified the alignment requirements for operand start addresses, the description in the specific C API prevails.

> [!NOTE] Note
>
> The total capacities of UB and L1 Buffer are fixed, but the user-usable capacity is not a fixed value. The Ascend C framework and compiler reserve part of the space in Cube and Vector fused operator development scenarios, and the actually usable space for users needs to subtract this reserved space. Users should confirm the available capacity based on the actual programming scenario, and ensure that the actually used space does not exceed the capacity.
<!-- end id2 -->

## General Address Overlap Constraints<a name="general-address-overlap-constraints"></a>

When using the high-dimensional splitting computation API, to save address space, developers can allocate a block of memory for both the source operand and the destination operand to use simultaneously (i.e., address overlap). Note the following constraints when using it:

- Within a single iteration: The source operand and the destination operand must overlap 100% completely. Partial overlap is not supported.
- Between multiple iterations: Overlap between the destination operand of a preceding iteration and the source operand of a subsequent iteration is not supported. For example, the destination operand of the Nth iteration is the source operand of the (N+1)th iteration (as shown in the figure below). In this case, the Nth iteration may overwrite the value of the source operand, causing the expected result to be unobtainable. In particular, for some binary computation APIs (asc_add, asc_sub, asc_mul, etc.), when the data type is half, int32_t, or float, overlap between the destination operand of a preceding iteration and the source operand of a subsequent iteration is supported: this applies only to the case where the destination operand overlaps the second source operand, and src1RepStride or dstRepStride must be 0.

**Figure 1** Address overlap example (not supported)

![Address overlap example (not supported)](../../figures/unsupported_address_overlap_example.png)

> [!NOTE] Note 
> The general address overlap constraints described in this section apply to general cases. If the API reference contains additional special descriptions, the description in the specific API prevails.
> If an API does not describe the address overlap constraint, address overlap for high-dimensional splitting computation is considered not supported, and the computation result may not meet expectations when addresses overlap.

## How to Use the High-Dimensional Splitting Computation API

> [!NOTE] Note 
>
> - This chapter explains the high-dimensional splitting computation API in the vector computation APIs.
> - In the following text, repeatTime, dataBlockStride, and repeatStride are general descriptions, and their names do not necessarily correspond completely to the parameter names in specific instructions. For example, the dataBlockStride parameter, which is the address stride between different DataBlocks within a single iteration, corresponds to the dst_block_stride and src_block_stride parameters in unary APIs, and to the dst_block_stride, src0_block_stride, and src1_block_stride parameters in binary APIs. You can find the description of the parameter meaning in the parameter description of the specific API.
> - The unit of the dataBlockStride and repeatStride parameters is DataBlock (32 bytes) by default. For APIs with special notes, the description in the API prevails.

Using the high-dimensional splitting computation API can fully leverage hardware advantages, allowing developers to control the iterative execution of instructions and the address intervals of operands, providing more flexible functionality.

Vector computation is performed by the Vector compute unit. Both the source operands and destination operands of vector computation are stored in the UB. In each iteration, the Vector compute unit reads 8 DataBlocks from the UB (the addresses within each DataBlock are consecutive, and each DataBlock is 32 bytes in length), performs computation, and writes the results to the corresponding 8 DataBlocks. The following figure shows the schematic diagram of Exp computation on 8 DataBlocks within a single iteration.

**Figure 2** Schematic diagram of Exp computation on 8 DataBlocks within a single iteration

![Schematic diagram of Exp computation on 8 DataBlocks within a single iteration](../../figures/in_repeat_datablock.png)

- Vector computation APIs allow developers to configure the number of iterations through repeatTime, thereby controlling the execution of multiple iterations of an instruction. Assuming repeatTime is set to 2, the Vector compute unit performs 2 iterations of computation, producing 2 \* 8 (8 DataBlocks per iteration) \* 32 bytes (32 bytes per DataBlock) = 512 bytes of results. If the data type is half, 256 elements are computed. The following figure shows the schematic diagram of Exp computation over 2 iterations. Due to hardware limitations, repeatTime cannot exceed 255.

    **Figure 3** Exp computation over 2 iterations

    ![Exp computation over 2 iterations](../../figures/exp_2_repeat.png)

- For data within the same iteration, you can use the mask parameter to perform a mask operation to control the number of elements that actually participate in the computation. The following figure shows the schematic diagram of controlling which elements participate in the computation bit by bit using the mask bit-by-bit mode during Abs computation, where 1 indicates participation in the computation and 0 indicates non-participation.

    **Figure 4** Schematic diagram of mask operation through the mask parameter (taking the float data type as an example)

    ![Schematic diagram of mask operation through the mask parameter (taking the float data type as an example)](../../figures/mask_proc.png)

- The Vector compute unit also supports vector computation with intervals, which is configured through dataBlockStride (the address stride between different DataBlocks within a single iteration) and repeatStride (the address stride of the same DataBlock between adjacent iterations).
  - dataBlockStride <br/>
    To control the data processing stride within a single iteration, set dataBlockStride, which is the address stride between different DataBlocks within the same iteration. The following figure shows a schematic diagram of a non-consecutive scenario within a single iteration. In this example, dataBlockStride of the source operand is set to 2, indicating that the address stride (the interval between start addresses) between different DataBlocks within a single iteration is 2 DataBlocks.<br/>
    **Figure 5** Schematic diagram of a non-consecutive scenario within a single iteration

    ![Schematic diagram of a non-consecutive scenario within a single iteration](../../figures/1_repeat.png)

  - repeatStride
    When repeatTime is greater than 1 and multiple iterations are required to complete the vector computation, you can reasonably set the value of repeatStride, which is the address stride of the same DataBlock between adjacent iterations, according to different usage scenarios.<br/>
    The following figure shows a schematic diagram of a non-consecutive scenario between multiple iterations. In this example, repeatStride of both the source operand and the destination operand is set to 9, indicating that the interval between the start addresses of the same DataBlock between adjacent iterations is 9 DataBlocks. The same DataBlock refers to a DataBlock at the same position within an iteration. For example, src1 and src9 in the following figure are in adjacent iterations and are both at the first DataBlock position within the iteration, and their interval is the value of repeatStride. <br/>
    **Figure 6** Schematic diagram of a non-consecutive scenario between multiple iterations

    ![Schematic diagram of a non-consecutive scenario between multiple iterations](../../figures/multi_repeat.png)

The following sections provide detailed configuration instructions and examples for **dataBlockStride**, **repeatStride**, and **mask**.

### dataBlockStride

dataBlockStride refers to the address stride between different DataBlocks within the same iteration.

- For consecutive computation, set dataBlockStride to 1 to process the 8 DataBlocks within the same iteration consecutively.
- For non-consecutive computation, when the dataBlockStride value is greater than 1 (such as 2), an interval of one DataBlock appears between different DataBlocks within the same iteration when reading data, as shown in the following figure. <br/>

**Figure 7** Examples of different dataBlockStride values

![Examples of different dataBlockStride values](../../figures/dataBlockStride_diff.png)

### repeatStride<a name="repeatStride"></a>

repeatStride refers to the address stride of the same DataBlock between adjacent iterations.

- **Consecutive computation scenario:** Assume a Tensor is defined for both the destination operand and the source operand to use simultaneously (i.e., address overlap), with repeatStride set to 8. In this case, the Vector compute unit reads 8 consecutive DataBlocks in the first iteration and the next 8 consecutive DataBlocks in the second iteration, completing the computation of all input data through multiple iterations.

    ![Consecutive computation scenario](../../figures/repeatStride_4.png)

- **Non-consecutive computation scenario:** When repeatStride is greater than 8 (such as 10), the data read by the Vector compute unit between adjacent iterations is non-consecutive in address, with an interval of 2 DataBlocks.

    ![Non-consecutive computation scenario](../../figures/repeatStride_3.png)

- **Repeated computation scenario:** When repeatStride is set to 0, the Vector compute unit repeatedly reads and computes the first 8 consecutive DataBlocks.

    ![Repeated computation scenario](../../figures/repeatStride_2.png)

- **Partial repeated computation:** When repeatStride is greater than 0 and less than 8, part of the data between adjacent iterations is repeatedly read and computed by the Vector compute unit. This situation is generally not involved in common scenarios.

    ![Partial repeated computation](../../figures/repeatStride_1.png)

## Mask Operations

mask is used to control which elements participate in the computation within each iteration. It can control, bit by bit, which elements participate in the computation. A bit value of 1 indicates participation in the computation, and 0 indicates non-participation.
The actual value range of mask is related to the data type of the operand. When the operand is 16-bit, mask contains 2 uint64_t values, with mask0 and mask1 ∈ [0, 2^64-1] and not both 0. When the operand is 32-bit, mask contains 1 uint64_t value, with mask0 ∈ (0, 2^64-1]. When the operand is 64-bit, mask contains 1 uint64_t value, with mask0 ∈ (0, 2^32-1]. <br/>

<!-- npu="A3,910b" id5 -->
For [NPU architecture version 2201](../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch), the first-n-data computation (consecutive computation) API overwrites the Mask value. After calling such an API, if a high-dimensional splitting computation API needs to be called subsequently, [asc_set_vector_mask](vector_compute/vector_mask_config/asc_set_vector_mask.md) must be called first to reset the Mask value; otherwise, the computation result may not meet expectations.
<!-- end id5 -->

The specific examples are as follows:

```cpp
// The data type is int16_t.
uint64_t mask[2] = {6148914691236517205, 6148914691236517205};
repeatTime = 1; // There are 128 elements in total, and a single iteration can process 128 elements, so repeatTime = 1.
dst_block_stride = 1;
src0_block_stride = 1;
src1_block_stride = 1; // Consecutively read and write data within a single iteration.
dst_repeat_stride = 8;
src0_repeat_stride = 8;
src1_repeat_stride = 8;  // Consecutively read and write data between iterations.

asc_set_vector_mask(mask[1], mask[0]);
asc_add(dstLocal, src0Local, src1Local, repeatTime, dst_block_stride, src0_block_stride, src1_block_stride, dst_repeat_stride, src0_repeat_stride, src1_repeat_stride);
```

The result is as follows:

```text
Input data (src0Local): [1 2 3 ... 64 ...127 128]
Input data (src1Local): [1 2 3 ... 64 ...127 128]
Output data (dstLocal):  [2 undefined 6 ... undefined  ...254 undefined]
```

The mask process is as follows:<br/>
mask={6148914691236517205, 6148914691236517205} (Note: 6148914691236517205 represents the 64-bit binary number 0b010101....01, and mask is arranged from low bit to high bit)
![int16_t high-dimensional splitting summation example](../../figures/mask_proc1.png)

```cpp
// The data type is int32_t.
uint64_t mask[1] = {6148914691236517205};
repeatTime = 1; // There are 64 elements in total, and a single iteration can process 64 elements, so repeatTime = 1.
dst_block_stride = 1;
src0_block_stride = 1;
src1_block_stride = 1; // Consecutively read and write data within a single iteration.
dst_repeat_stride = 8;
src0_repeat_stride = 8;
src1_repeat_stride = 8; // Consecutively read and write data between iterations.

asc_set_vector_mask(0, mask[0]);
asc_add(dstLocal, src0Local, src1Local, repeatTime, dst_block_stride, src0_block_stride, src1_block_stride, dst_repeat_stride, src0_repeat_stride, src1_repeat_stride);
```

The result is as follows:

```text
Input data (src0Local): [1 2 3 ... 63 64]
Input data (src1Local): [1 2 3 ... 63 64]
Output data (dstLocal): [2 undefined 6 ... 126 undefined]
```

The mask process is as follows:<br/>
mask={6148914691236517205, 0} (Note: 6148914691236517205 represents the 64-bit binary number 0b010101....01)
![int32_t high-dimensional splitting summation example](../../figures/mask_proc2.png)

## Allocating Memory as an Array<a name="allocating-memory-as-an-array"></a>

The compiler supports allocating memory as an array. However, note the following constraints:

- Applying for memory in array mode cannot be mixed with the asc_get_phy_buf_addr API. Otherwise, address overlap may occur.
- Multi-dimensional arrays and nested arrays are not supported.
- When encapsulated into a data structure, implicit construction is not supported.
- Dynamic arrays are not supported.

The basic usage is as follows:

```cpp
// The array length must be a compile-time constant.
constexpr uint32_t src_len = 1024;
constexpr uint32_t dst_len = 128;

// Method 1: Use directly.
__ubuf__ float src[src_len];
__ubuf__ float dst[dst_len];

// Method 2: Encapsulate into a structure for use.
struct UbBuff {
    float src[src_len];
    float dst[dst_len];
}
__ubuf__ UbBuff buff{}; // {} must be added; implicit construction is not supported.

// Examples of unsupported scenarios:
__ubuf__ UbBuff buff[32];  // Array nesting is not supported; UbBuff also contains an array.
__ubuf__ float buff[src_len][dst_len]; // Multi-dimensional arrays are not supported.
__ubuf__ float buff[result_len]; // Dynamic arrays are not supported. result_len is the computation result of a preceding operation.

// Mixing the two address allocation methods is not supported. In the following code, the start positions of src0 and src1 obtained are the same:
__ubuf__ float* src0 = (__ubuf__ float*)asc_get_phy_buf_addr(0);
__ubuf__ float src1[src_len];
```
