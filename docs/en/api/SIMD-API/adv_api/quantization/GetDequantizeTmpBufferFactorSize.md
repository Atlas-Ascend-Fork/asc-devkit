# GetDequantizeTmpBufferFactorSize

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T03:40:56.667Z pushedAt=2026-12-28T11:34:27.191Z nl=2 -->

## Description

This API is used to obtain maxLiveNodeCnt and extraBuf. With a fixed space size, the maximum number of elements computed by the operator per call can be calculated using maxLiveNodeCnt and extraBuf. maxLiveNodeCnt indicates how many times the temporary space is relative to the space occupied by the data size of a single computation; extraBuf indicates the size of the additional temporary space used.

The derivation examples are as follows:

- The operator implementation needs to call the Dequantize API. The developer reserves a space of currBuff size for it, and uses the GetDequantizeTmpBufferFactorSize API to obtain the output values maxLiveNodeCnt and extraBuf. The maximum number of elements computed by the operator per call can be derived as follows:

    **currentShapeSize = \(currBuff - extraBuf\) / maxLiveNodeCnt / typeSize**

- The operator implementation needs to call two kernel function-side APIs KernelIntf1 and KernelIntf2. Using the two sets of output values \(maxLiveNodeCnt and extraBuf\) from the two GetXxxTmpBufferFactorSize APIs (where Xxx is the two advanced APIs to be called) and the current temporary space, the maximum number of elements currentShapeSize that can be computed per call is derived as follows:

    **currentShapeSize1 = \(currBuff - extraBuf1\) / maxLiveNodeCnt1 / typeSize**

    **currentShapeSize2 = \(currBuff - extraBuf2\) / maxLiveNodeCnt2 / typeSize**

    **currentShapeSize = min\(currentShapeSize1, currentShapeSize2\)**

Note that currBuff in the preceding text indicates the space available for API computation, from which the space for user input and output must be excluded. In addition, the maxLiveNodeCnt value obtained by the API may be 0. When performing the calculation, ensure that this value is not 0 to avoid a division-by-zero error.

## Prototype

```cpp
void GetDequantizeTmpBufferFactorSize(const AscendC::TensorShape& srcShape, uint32_t& maxLiveNodeCnt, uint32_t& extraBuf)
```

## Parameters

**Table 1**  Parameter List

| Parameter | Input/Output | Description |
| --- | --- | --- |
| srcShape | Input | Shape information of the input srcTensor. The parameter type is [AscendC::TensorShape](../data_structures/TensorShape.md). |
| maxLiveNodeCnt | Output | Maximum number of live nodes, which indicates how many times the temporary space is relative to the space occupied by the data size of a single computation. |
| extraBuf | Output | Size of the additional temporary space used, in bytes. |

## Return Value

None

## Constraints

When currentShapeSize \* typeSize derived from maxLiveNodeCnt and extraBuf is less than 256B, currentShapeSize is rounded up to the value of 256B/typeSize.

## Examples

```cpp
std::vector<int64_t> shapeVec = {2, 1024};
AscendC::TensorShape srcShape(shapeVec);
uint32_t maxLiveNodeCnt = 0;
uint32_t extraBuf = 0;
AscendC::GetDequantizeTmpBufferFactorSize(srcShape, maxLiveNodeCnt, extraBuf);
```
