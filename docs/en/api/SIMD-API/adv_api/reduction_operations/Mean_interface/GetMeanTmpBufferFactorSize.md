# GetMeanTmpBufferFactorSize

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T03:45:40.496Z pushedAt=2026-12-28T11:34:27.196Z nl=2 -->

## Description

This API is used to obtain maxLiveNodeCount and extraBuf. With a fixed space size, maxLiveNodeCount and extraBuf can be used to estimate the maximum number of elements in a single calculation of the operator. maxLiveNodeCount indicates the multiple of the temporary space size relative to the space occupied by the data size of a single calculation; extraBuf indicates the size of additional temporary space used.

The derivation examples are as follows:

- The operator implementation requires calling the **Mean** API. The developer reserves a space of currBuff size for it, and uses the **GetMeanTmpBufferFactorSize** API to obtain the output values **maxLiveNodeCount** and **extraBuf**. The maximum number of elements in a single calculation can be derived as follows:

    **currentShapeSize = \(currBuff - extraBuf\) / maxLiveNodeCount / typeSize**

- The operator implementation requires calling two kernel function-side APIs **KernelIntf1** and **KernelIntf2**. Using the two sets of output values \(maxLiveNodeCount and extraBuf\) from the two **GetXxxTmpBufferFactorSize** APIs (where Xxx is the two advanced APIs to be called) and the current temporary space, the maximum number of elements **currentShapeSize** that can be computed in a single calculation is derived as follows:

    **currentShapeSize1 = \(currBuff - extraBuf1\) / maxLiveNodeCount1 / typeSize**

    **currentShapeSize2 = \(currBuff - extraBuf2\) / maxLiveNodeCount2 / typeSize**

    **currentShapeSize = min\(currentShapeSize1 , currentShapeSize2\)****

Note that currBuff in the preceding text indicates the space available for API computation, from which the space for user input and output must be excluded.

## Prototype

```cpp
void GetMeanTmpBufferFactorSize(const uint32_t typeSize, uint32_t& maxLiveNodeCount, uint32_t& extraBuffer)
```

## Parameters

**Table 1**  Parameter List

| Parameter | Input/Output | Description |
| --- | --- | --- |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| maxLiveNodeCount | Output | Maximum number of live nodes, indicating how many times the temporary space is the space occupied by the data volume of a single computation. |
| extraBuffer | Output | Size of additional temporary space used, in bytes. |

## Return Value

None

## Constraints

When the currentShapeSize \* typeSize derived from maxLiveNodeCount and extraBuffer is less than 256B, currentShapeSize is rounded up to the value of 256B/typeSize.

## Examples

For the complete call example, see [More Examples](../../math_compute/more_examples.md).

```cpp
uint32_t maxLiveNodeCount = 0;
uint32_t extraBuf = 0;
AscendC::GetMeanTmpBufferFactorSize(typeSize, maxLiveNodeCount, extraBuf);
```
