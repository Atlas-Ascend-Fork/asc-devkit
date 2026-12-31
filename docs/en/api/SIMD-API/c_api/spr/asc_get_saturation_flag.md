# asc_get_saturation_flag

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:09:59.897Z pushedAt=2026-12-28T11:33:30.971Z nl=2 -->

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

Reads whether saturation is currently enabled by saturation mode type, and returns a boolean result.

## Prototype

```c
__aicore__ inline bool asc_get_saturation_flag(asc_saturation_mode saturation_mode)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| saturation_mode | Input | Saturation mode type. For values, see [asc_saturation_mode](../defs/enum/asc_saturation_mode.md). |

## Return Value

`true` indicates that saturation is enabled in the current mode; `false` indicates not enabled (truncated for INT; non-saturated or truncated for FLOAT/FLOAT8/CAST).

## Pipeline Type

PIPE_S

## Constraints

- The return value is the result at the API semantic layer: `true` indicates that saturation is enabled in the mode, and `false` indicates not enabled (truncated for INT; non-saturated or truncated for FLOAT/FLOAT8/CAST). For the semantic differences between modes, see Table 1 in [asc_set_saturation_flag](asc_set_saturation_flag.md).
- For the `CAST` mode, even if this API returns `true`, the saturation policy must also be `USE_GLOBAL` for the CAST saturation configuration to actually take effect in precision conversion. For details, see [asc_set_saturation_strategy](asc_set_saturation_strategy.md).

## Examples

Scenario: In a dynamic quantization scenario, overflow must saturate to ±MAX rather than be truncated. The policy must first be set to `USE_GLOBAL` and CAST saturation enabled.

```cpp
// Outside SIMD_VF: asc_get_saturation_flag queries the current CAST saturation switch.
bool cast_sat_enabled = asc_get_saturation_flag(asc_saturation_mode::CAST);
asc_override_strategy old_strategy = asc_get_saturation_strategy();

if (!cast_sat_enabled) {
    asc_set_saturation_strategy(asc_override_strategy::USE_GLOBAL);
    asc_set_saturation_flag(asc_saturation_mode::CAST, true);
}

asc_copy_gm2ub_align(act_ub, act_gm, act_burst_bytes);
asc_copy_gm2ub_align(bias_ub, bias_gm, bias_burst_bytes);
asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);

// Inside the vector computation loop: float→int32 after activation + bias addition (global CAST saturation takes effect).

// Outside SIMD_VF: if CAST saturation was temporarily enabled in this segment, restore the configuration from before entering this segment.
if (!cast_sat_enabled) {
    asc_set_saturation_flag(asc_saturation_mode::CAST, false);
    asc_set_saturation_strategy(old_strategy);
}
```

For the data movement and Reg cast modes, see the [Cast example](../../../../../../examples/02_simd_c_api/03_c_api/02_reg_vector_compute/cast).
