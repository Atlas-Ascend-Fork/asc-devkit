# GetRankDim

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T02:35:21.335Z pushedAt=2026-12-28T11:34:27.061Z nl=2 -->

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
- AI Core of Atlas inference products: Not supported
- Vector Core of Atlas inference products: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/HCCL_communication/HCCL_Kernel/GetRankDim_res.md#id1 -->

## Description

Obtains the number of cards in the communicator. This API works on all cores by default. You can also call [GetBlockIdx](../../../basic_api/tool_interface/system_resources_and_variables/GetBlockIdx.md) before calling this API to specify that it runs on a specific core.

## Prototype

```cpp
__aicore__ inline uint32_t GetRankDim()
```

## Parameters

None

## Return Value

The number of cards in the communicator.

## Constraints

None

## Examples

See the example in [GetWindowsInAddr](GetWindowsInAddr.md).
