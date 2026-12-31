# GetAcosTmpBufferFactorSize

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:49:14.980Z pushedAt=2026-12-28T11:34:27.082Z nl=2 -->

## Description

This API is used to obtain maxLiveNodeCount and extraBuffer. With a fixed space size, the maximum number of elements in a single calculation of the operator can be estimated based on maxLiveNodeCount and extraBuffer. maxLiveNodeCount indicates the multiple of the temporary space size to the space occupied by the data size of a single calculation; extraBuffer indicates the size of the additional temporary space used.

The derivation examples are as follows:

- The operator implementation needs to call the Acos API. The developer reserves a space of currBuff size for it, and uses the GetAcosTmpBufferFactorSize API to obtain the output values maxLiveNodeCount and extraBuffer. The maximum number of elements in a single calculation of the operator can be derived as follows:

    **currentShapeSize = \(currBuff - extraBuffer\) / maxLiveNodeCount / typeSize**

- The operator implementation needs to call two kernel function-side APIs **KernelIntf1** and **KernelIntf2**. Using the two sets of output values \(maxLiveNodeCount and extraBuffer\) from the two **GetXxxTmpBufferFactorSize** APIs (where Xxx is the two advanced APIs to be called) and the current temporary space, the maximum number of elements **currentShapeSize** that can be computed at a time is derived as follows:

    **currentShapeSize1 = \(currBuff - extraBuffer1\) / maxLiveNodeCount1 / typeSize**

    **currentShapeSize2 = \(currBuff - extraBuffer2\) / maxLiveNodeCount2 / typeSize**

    **currentShapeSize = min\(currentShapeSize1, currentShapeSize2\)**

Note that currBuff in the preceding text indicates the space available for API computation, from which the space for user input and output must be excluded. In addition, the maxLiveNodeCount value obtained by the API may be 0, so you need to check that this value is not 0 during computation to avoid a division-by-zero error.

## Prototype

```cpp
void GetAcosTmpBufferFactorSize(const uint32_t typeSize, uint32_t& maxLiveNodeCount, uint32_t& extraBuffer)
```

## Parameters

**Table 1**  Parameter List

| Parameter | Input/Output | Description |
| --- | --- | --- |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| maxLiveNodeCount | Output | Maximum number of live nodes, indicating how many times the temporary space is the space occupied by the data volume of a single computation. |
| extraBuffer | Output | Size of the additional temporary space used, in bytes. |

## Return Value

None

## Constraints

When the currentShapeSize \* typeSize derived from maxLiveNodeCount and extraBuffer is less than 256B, currentShapeSize is rounded up to the value of 256B/typeSize.

## Examples

For the complete call example, see [More Examples](../more_examples.md).

```cpp
uint32_t maxLiveNodeCount = 0;
uint32_t extraBuffer = 0;
AscendC::GetAcosTmpBufferFactorSize(typeSize, maxLiveNodeCount, extraBuffer);
```
