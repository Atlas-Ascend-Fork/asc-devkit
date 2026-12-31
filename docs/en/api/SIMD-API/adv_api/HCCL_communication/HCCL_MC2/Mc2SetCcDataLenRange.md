# Mc2SetCcDataLenRange

<!-- md-trans-meta sourceCommit=0abbc200556d7aa85d42997cf26b67ac564e2194 translatedAt=2026-12-09T02:42:15.890Z pushedAt=2026-12-28T11:34:27.071Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
- Atlas inference products Vector Core: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_MC2/Mc2SetCcDataLenRange_res.md#id1 -->

## Description

Sets the data length range of the MC2 communication parameter object, which is used to filter algorithms when [Mc2GetSupportAlgList](Mc2GetSupportAlgList.md) queries the list of available algorithms: only algorithms whose length conditions overlap with this range are listed. Both minLen and maxLen are the single-device data length (number of data items per single-device × number of bytes occupied by a single data item), not the total data size across all devices. The list indicates that a usable data length exists within this range, not that all lengths within the range are usable.

The query range is the closed interval [minLen, maxLen], inclusive of both endpoints. If this API is not called or is set to (0, 0), the query is not filtered by length. This API only affects the query result and does not affect the communication resource application or the communication server startup process.

## Prototype

```cpp
extern Mc2Result __attribute__((visibility("default"))) Mc2SetCcDataLenRange(void* ccArgs, uint64_t minLen, uint64_t maxLen)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| ccArgs | Input | Pointer to the MC2 communication parameter object returned by [Mc2GetCcArgs](Mc2GetCcArgs.md). |
| minLen | Input | Lower bound of the data length, which is the number of data items per single-device × number of bytes occupied by a single data item. |
| maxLen | Input | Upper bound of the data length, which must be greater than or equal to minLen. |

## Return Value

Returns a value of the HcclResult type. For details, see the following table.

**Table 2** Return values

| Return Value | Description |
| --- | --- |
| HCCL_SUCCESS | The setting succeeds. |
| HCCL_E_PTR | ccArgs is a null pointer. |
| HCCL_E_PARA | minLen is greater than maxLen. |

## Constraints

None

## Examples

```cpp
// Each device sends sendCount FP32 data items, with the actual data size rounded up by at most 16 data items:
Mc2Result ret = Mc2SetCcDataLenRange(ccArgs, sendCount * sizeof(float), (sendCount + 16) * sizeof(float));
```
