# asc_get_saturation_strategy

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:10:08.637Z pushedAt=2026-12-28T11:33:30.972Z nl=2 -->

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

The header file path is `"c_api/spr/spr.h"`.

Reads the current saturation control strategy. By default, the global saturation configuration is enabled:

- When the current configuration is set through the single-instruction/API path, `asc_override_strategy::USE_API` is returned.
- When the current configuration is the global saturation configuration, `asc_override_strategy::USE_GLOBAL` is returned.

It is commonly used to save the original configuration before temporarily switching the strategy, or to perform readback verification in conjunction with [asc_set_saturation_strategy](asc_set_saturation_strategy.md).

## Prototype

```c
__aicore__ inline asc_override_strategy asc_get_saturation_strategy()
```

## Parameters

None

## Return Value

Current saturation control strategy, of type [asc_override_strategy](../defs/enum/asc_override_strategy.md).

## Pipeline Type

PIPE_S

## Constraints

None

## Examples

Scenario: In a dynamic quantize scenario, overflow must saturate to ±MAX instead of being truncated. The strategy must first be set to `USE_GLOBAL` and CAST saturation enabled.

```cpp
// Outside SIMD_VF: Save and switch the saturation strategy (before the dynamic quantize segment starts).
asc_override_strategy old_strategy = asc_get_saturation_strategy();
bool old_cast_sat = asc_get_saturation_flag(asc_saturation_mode::CAST);
asc_set_saturation_strategy(asc_override_strategy::USE_GLOBAL);
asc_set_saturation_flag(asc_saturation_mode::CAST, true);

asc_copy_gm2ub_align(act_ub, act_gm, act_burst_bytes);
asc_copy_gm2ub_align(bias_ub, bias_gm, bias_burst_bytes);
asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);

// Inside the vector computation loop: float to int32 after activation + bias addition (global CAST saturation takes effect).

// Outside SIMD_VF: Restore the configuration saved before entering this segment.
asc_set_saturation_flag(asc_saturation_mode::CAST, old_cast_sat);
asc_set_saturation_strategy(old_strategy);
```
