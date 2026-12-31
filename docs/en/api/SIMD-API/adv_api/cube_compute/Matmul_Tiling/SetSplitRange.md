# SetSplitRange

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:25:34.298Z pushedAt=2026-12-28T11:34:27.050Z nl=2 -->

## Description

Setting the maximum and minimum values of baseM/baseN/baseK. Currently, Tiling does not support this functionality.

## Prototype

```cpp
int32_t SetSplitRange(int32_t maxBaseM = -1, int32_t maxBaseN = -1, int32_t maxBaseK = -1, int32_t minBaseM = -1, int32_t minBaseN = -1, int32_t minBaseK = -1)
```

## Parameters

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| maxBaseM | Input | Sets the maximum baseM value. The default value is -1, which indicates that no maximum baseM value is specified, and the value is calculated by the Tiling function. |
| maxBaseN | Input | Sets the maximum baseN value. The default value is -1, which indicates that no maximum baseN value is specified, and the value is calculated by the Tiling function. |
| maxBaseK | Input | Sets the maximum baseK value. The default value is -1, which indicates that no maximum baseK value is specified, and the value is calculated by the Tiling function. |
| minBaseM | Input | Sets the minimum baseM value. The default value is -1, which indicates that no minimum baseM value is specified, and the value is calculated by the Tiling function. |
| minBaseN | Input | Sets the minimum baseN value. The default value is -1, which indicates that no minimum baseN value is specified, and the value is calculated by the Tiling function. |
| minBaseK | Input | Sets the minimum baseK value. The default value is -1, which indicates that no minimum baseK value is specified, and the value is calculated by the Tiling function. |

## Return Value

-1 indicates that the setting failed; 0 indicates that the setting succeeded.

## Constraints

If **baseM**/**baseN**/**baseK** are not aligned to C0\_size, the value is aligned to C0\_size when computing **Tiling**. Note that the half/bfloat16\_t data type has a C0\_size of 16, the float data type has a C0\_size of 8, the int8\_t data type has a C0\_size of 32, and the int4b\_t data type has a C0\_size of 64.
