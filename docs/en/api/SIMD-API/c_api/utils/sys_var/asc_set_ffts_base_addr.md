# asc_set_ffts_base_addr

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:21:27.320Z pushedAt=2026-12-28T11:33:31.001Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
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
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/utils/sys_var.h"`.

Use this API before [asc_sync_block_wait](../../sync/inter_core_sync/asc_sync_block_wait.md) and [asc_sync_block_arrive](../../sync/inter_core_sync/asc_sync_block_arrive.md) to set the base address of the inter-core synchronization register. The base address must be obtained on the host side by calling the API aclrtGetHardwareSyncAddr and then passed as a parameter.

```cpp
aclError aclrtGetHardwareSyncAddr(void **addr);
```

## Prototype

```cpp
__aicore__ inline void asc_set_ffts_base_addr(uint64_t config)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| config | Input | Base address for inter-core synchronization. Value range: [0, 2^48-1]. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- This API must be used to set the base address before using [asc_sync_block_wait](../../sync/inter_core_sync/asc_sync_block_wait.md) and [asc_sync_block_arrive](../../sync/inter_core_sync/asc_sync_block_arrive.md).

## Examples

```cpp
// Call the API aclrtGetHardwareSyncAddr on the host side to obtain the inter-core synchronization base address ffts_addr.
uint64_t config = *(__gm__ uint64_t*)ffts_addr;
asc_set_ffts_base_addr(config);
```
