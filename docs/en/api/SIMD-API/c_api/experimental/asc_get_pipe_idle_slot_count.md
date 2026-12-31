# Querying the Idle Slot of the Instruction Issue Queue

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:27:07.863Z pushedAt=2026-12-28T11:33:30.803Z nl=2 -->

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
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/experimental/asc_get_pipe_idle_slot_count.h"`.

This API is a test API and may be adjusted or improved in later versions, with no guarantee of backward compatibility. To compile it, define the `CANN_ASC_USE_EXPERIMENTAL` macro and explicitly include the specified test header file.

This API is used to obtain the current idle slot count of the issue queue corresponding to a specified pipeline. An idle slot indicates the number of instructions pending issue that the issue queue can still accept, and can be used to observe queue occupancy. The API includes the following six functions. The pipeline queried by each function, the applicable AI Core, and the maximum idle slot count are as follows:

<a id="table1"></a>
**Table 1** Correspondence between API, pipeline, and maximum value

| Function | Queried pipeline | Applicable AI Core | Maximum idle slot count |
| --- | --- | --- | --- |
| `asc_get_pipe_mte2_idle_slot_count` | PIPE_MTE2 | AIC, AIV | AIC: 16; AIV: 16 |
| `asc_get_pipe_mte3_idle_slot_count` | PIPE_MTE3 | AIV | 16 |
| `asc_get_pipe_v_idle_slot_count` | PIPE_V | AIV | 32 |
| `asc_get_pipe_m_idle_slot_count` | PIPE_M | AIC | 16 |
| `asc_get_pipe_mte1_idle_slot_count` | PIPE_MTE1 | AIC | 32 |
| `asc_get_pipe_fix_idle_slot_count` | PIPE_FIX | AIC | 32 |

## Prototype

  ```c
  // Obtain the idle slot count of the PIPE_MTE2 issue queue.
  __aicore__ inline uint8_t asc_get_pipe_mte2_idle_slot_count()
  // Obtain the idle slot count of the PIPE_MTE3 issue queue.
  __aicore__ inline uint8_t asc_get_pipe_mte3_idle_slot_count()
  // Obtain the idle slot count of the PIPE_V issue queue.
  __aicore__ inline uint8_t asc_get_pipe_v_idle_slot_count()
  // Obtain the idle slot count of the PIPE_M issue queue.
  __aicore__ inline uint8_t asc_get_pipe_m_idle_slot_count()
  // Obtain the idle slot count of the PIPE_MTE1 issue queue.
  __aicore__ inline uint8_t asc_get_pipe_mte1_idle_slot_count()
  // Obtain the idle slot count of the PIPE_FIX issue queue.
  __aicore__ inline uint8_t asc_get_pipe_fix_idle_slot_count()
  ```

## Parameters

None

## Return Value

Returns the current idle slot count of the corresponding issue queue, with the data type `uint8_t`.

## Pipeline Type

PIPE_S.

## Constraints

- Before using this API, include the header file `c_api/experimental/asc_get_pipe_idle_slot_count.h`.
- Before use, add the compile option `-DCANN_ASC_USE_EXPERIMENTAL` to enable the test feature.
- Each API supports only the AI Core types listed in [Table 1 Correspondence between API, pipeline, and maximum value](#table1). When called on an unsupported AI Core type, the API returns 0. In this case, it is impossible to distinguish between the case where the issue queue has no idle slot and the case where the current AI Core type does not support the API.

## Examples

The following example queries whether the PIPE_MTE2 issue queue has an idle slot. When the idle slot count is greater than 0, `has_mte2_idle_slot` returns `true`; otherwise, it returns `false`.

```cpp
#include "c_api/experimental/asc_get_pipe_idle_slot_count.h"

__aicore__ inline bool has_mte2_idle_slot()
{
    return asc_get_pipe_mte2_idle_slot_count() > 0;
}
```
