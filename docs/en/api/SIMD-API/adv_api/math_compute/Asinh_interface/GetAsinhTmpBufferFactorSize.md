# GetAsinhTmpBufferFactorSize

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:52:29.109Z pushedAt=2026-12-28T11:34:27.088Z nl=2 -->

## Description

The Asinh API on the kernel side requires you to reserve/allocate temporary space during computation. The maximum temporary space (maxTmpBuffer) and the input space (inputSize \* typeSize) have the following relationship:

**maxTmpBuffer = maxLiveNodeCount \* inputSize \* typeSize + extraBuf**

maxLiveNodeCount indicates the maximum temporary space is a multiple of the input space; extraBuf indicates the size of additional temporary space used.

This API is used to get maxLiveNodeCount and extraBuf. With a fixed space size, the maximum number of elements computed by the operator in a single pass can be inferred from maxLiveNodeCount and extraBuf. In addition, the maxLiveNodeCount value obtained by the API may be 0. When computing, check that this value is not 0 to avoid a division-by-zero error.

The following is an example:

The operator implementation needs to call the Asinh API. The developer reserves a space of currBuff size for it, and uses the GetAsinhTmpBufferFactorSize API to obtain the output values maxLiveNodeCount and extraBuf. The maximum number of elements computed by the Asinh operator in a single pass can be inferred through backward inference as follows:

**currentShapeSize = \(currBuff - extraBuf\) / maxLiveNodeCount / typeSize**

## Prototype

```cpp
void GetAsinhTmpBufferFactorSize(const uint32_t typeSize, uint32_t& maxLiveNodeCount, uint32_t& extraBuf)
```

## Parameters

**Table 1**  Parameter List

| Parameter | Input/Output | Description |
| --- | --- | --- |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| maxLiveNodeCount | Output | Maximum number of live nodes, indicating how many times the maximum temporary space is the space occupied by the input. |
| extraBuf | Output | Size of the additional temporary space used, in bytes. |

## Return Value

None

## Constraints

When the currentShapeSize  \* typeSize derived from maxLiveNodeCount and extraBuf is less than 256B, currentShapeSize is rounded up to the value of 256B/typeSize.

## Examples

```cpp
// Get maxLiveNodeCount and extraBuf for the Asinh operation with input type half.
uint32_t typeSize = sizeof(half);
uint32_t maxLiveNodeCount = 0;
uint32_t extraBuf = 0;

AscendC::GetAsinhTmpBufferFactorSize(typeSize, maxLiveNodeCount, extraBuf);
```
