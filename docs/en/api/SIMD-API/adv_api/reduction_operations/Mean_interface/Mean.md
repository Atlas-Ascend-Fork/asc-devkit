# Mean

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T03:46:30.458Z pushedAt=2026-12-28T11:34:27.198Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- AI Core of Atlas inference products: Supported
- Vector Core of Atlas inference products: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/reduction_operations/Mean_interface/Mean_res.md#id1 -->

## Description

Calculates the average of elements along the last axis.

If the input is a vector, the elements in the vector are summed and averaged. If the input is a matrix, the elements are averaged along the last dimension. **This API supports input of up to two dimensions and does not support higher-dimensional input.**

As shown in the following figure, an averaging operation is performed on a two-dimensional matrix with shape \(4, 5\), and the output result is \[3, 8, 13, 18\].

![](../../../../figures/nz_reduce.png)

Before understanding the specific functions of the API, you need to understand some essential concepts: the number of rows of the data is called the **outer axis length (outter)**, the actual number of elements in each row is called the **actual number of elements on the inner axis (n)**, and the number of elements after the actual number of elements on the inner axis n is padded upward to 32-byte alignment is called the **number of elements on the inner axis after padding \(inner\)**. This API requires the inner axis length of the input to satisfy 32-byte alignment. Therefore, when the byte length occupied by n is not an integer multiple of 32 bytes, you need to pad it upward to an integer multiple of 32 bytes. In the following example, the element type is float, the actual number of elements n in each row is 5, and the occupied byte length is 20 bytes, which is not an integer multiple of 32 bytes. After padding upward, 32 bytes are obtained, corresponding to 8 elements. In the figure, padding represents the padding operation. The relationship between n and inner is as follows: **inner = \(n \*sizeof\(T\) + 32 - 1\) / 32 \* 32 / sizeof\(T\)**.

![](../../../../figures/nz_reduce_47.png)

## Prototype

- Pass temporary space through the sharedTmpBuffer input parameter.

    ```cpp
    template <typename T, typename accType = T, bool isReuseSource = false, bool isBasicBlock = false, int32_t reduceDim = -1>
    __aicore__ inline void Mean(const LocalTensor<T>& dstTensor, const LocalTensor<T>& srcTensor, const LocalTensor<uint8_t>& sharedTmpBuffer, const MeanParams& meanParams)
    ```

- The API framework allocates temporary space.

    ```cpp
    template <typename T, typename accType = T, bool isReuseSource = false, bool isBasicBlock = false, int32_t reduceDim = -1>
    __aicore__ inline void Mean(const LocalTensor<T>& dstTensor, const LocalTensor<T>& srcTensor, const MeanParams& meanParams)
    ```

Because the internal implementation of this API involves complex mathematical computation, additional temporary space is required to store intermediate variables during the computation. Temporary space supports two methods: **passing it through the sharedTmpBuffer input parameter** and **applying for it through the API framework**.

- Pass temporary space through the sharedTmpBuffer input parameter, and use this tensor as the temporary space for processing; the API framework no longer allocates it. With this method, you can manage the sharedTmpBuffer memory space yourself and reuse this portion of memory after the API call is complete. Memory is not repeatedly allocated and released, providing higher flexibility and higher memory utilization.
- The API framework allocates temporary space, so you do not need to allocate it, but you need to reserve the size of the temporary space.

When the temporary space is passed through sharedTmpBuffer, you need to allocate space for the tensor; when it is allocated by the API framework, you need to reserve the temporary space. The size of the temporary space, BufferSize, is obtained as follows: use the API provided in [GetMeanMaxMinTmpSize](GetMeanMaxMinTmpSize.md) to obtain the size of the space range to be reserved.

## Parameters

**Table 1**  Template parameter description

| Parameter | Description |
| --- | --- |
| T | Data type of the operands. Supported data types: half and float. |
| accType | Data type actually used in computation. If the precision of accType is higher than that of the input T, the input is converted to accType before computation, the computation is performed using accType, and the result is converted back to the original data type after completion. Promoting accType to a higher precision prevents data type overflow. When T is half, you can set accType to float to promote the half input to float for computation. The case where the precision of accType is lower than that of the input T is not supported. |
| isReuseSource | Whether the source operand is allowed to be modified. This parameter is reserved. Pass the default value false. |
| isBasicBlock | Reserved parameter, not supported yet. |
| reduceDim | Specifies the dimension along which the data is summed. This API implements summation along the last dimension and does not support the reduceDim parameter. Pass the default value -1. |

**Table 2**  API parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dstTensor | Output | Destination operand.<br><br>The type is [LocalTensor](../../../basic_api/data_structures/LocalTensor/LocalTensor.md), and the supported TPosition values are VECIN/VECCALC/VECOUT.<br><br>The output value requires outter * sizeof(T) bytes of space for storage. You need to allocate the actual memory space for dstTensor based on this size and the alignment requirements of the framework. |
| srcTensor | Input | Source operand.<br><br>The type is [LocalTensor](../../../basic_api/data_structures/LocalTensor/LocalTensor.md), and the supported TPosition values are VECIN/VECCALC/VECOUT.<br><br>The data type of the source operand must be consistent with that of the destination operand.<br><br>The input data shape is outter \* inner. The developer needs to allocate space of size outter \* inner \* sizeof(T) for it. |
| sharedTmpBuffer | Input | Temporary buffer.<br><br>The type is [LocalTensor](../../../basic_api/data_structures/LocalTensor/LocalTensor.md), and the supported TPosition values are VECIN/VECCALC/VECOUT.<br><br>Used to store intermediate variables during the complex internal computation of Mean. It is provided by you.<br><br>For how to obtain the temporary space size BufferSize, see [GetMeanMaxMinTmpSize](GetMeanMaxMinTmpSize.md). |
| MeanParams | Input | Shape information of srcTensor. The type is MeanParams, and its specific definition is shown in the following code, where the parameters mean:<br>outter: outer axis length of the input data.<br>inner: number of elements in the inner axis of the input data after padding to a 32-byte alignment, inner\*sizeof(T) must be an integer multiple of 32 bytes.<br>n: actual number of elements in the inner axis of the input data.<br>Note that MeanParams.inner is the value of MeanParams.n after upward 32-byte alignment, inner = (n \*sizeof(T) + 32 - 1) / 32 \* 32 / sizeof(T). Therefore, the size of MeanParams.n should satisfy: 1 <= MeanParams.n <= MeanParams.inner. |

```cpp
struct MeanParams {
    uint32_t outter = 1;
    uint32_t inner;
    uint32_t n;
};
```

## Return Value

None

## Constraints

- For the operand address alignment requirement, see [General Address Alignment Constraints](../../../general_description_and_constraints.md#alignment_requirements).
- **Overlapping between the source operand and destination operand addresses is not supported.**
- Overlapping between sharedTmpBuffer and the source operand or destination operand addresses is not supported.
- Currently, only ND-format input is supported. Other formats are not supported.
- For mean, the method used is to sum first and then divide. The underlying addition method used internally during summation is consistent with that used internally by [Sum](../Sum_interface/Sum.md), [ReduceSum](../../../basic_api/memory_vector_compute/reduction_compute/ReduceSum.md), and [ReduceRepeat](../../../basic_api/memory_vector_compute/reduction_compute/ReduceRepeat.md). It uses a binary tree method, adding pairwise. For details, see [Sum](../Sum_interface/Sum.md).

## Examples

```cpp
#include "kernel_operator.h"
// Define the shape information of srcTensor. The input element type is half, and the data is a 2*3 two-dimensional array.
AscendC::MeanParams meanParams;
// m is 2, and outter equals the value of m.
meanParams.outter = outter;
// n is 3.
meanParams.n = n;
// inner = (n * sizeof(half) + 32 - 1)/32 * 32 / sizeof(half) = 16
meanParams.inner = inner;
// T is half, and accTypes is the actual computation type, which is half here.
// dstLocal is the output data, srcLocal is the input data, and tmplocalTensor is the temporary buffer passed by the user.
// AscendC::Mean<T, accType>(dstLocal, srcLocal,tmplocalTensor, meanParams)
// tmplocalTensor can also be omitted.
// Call AscendC::Mean<T, accType>(dstLocal, srcLocal, meanParams) as follows:
```

The result is as follows:

```text
Input data (srcLocal): [[1 2 3 0 0 0 0 0 0 0 0 0 0 0 0 0],
                     [4 5 6 0 0 0 0 0 0 0 0 0 0 0 0 0]]
Output data (dstLocal): [2 5 0 0 0 0 0 0 0 0 0 0 0 0 0 0]
```
