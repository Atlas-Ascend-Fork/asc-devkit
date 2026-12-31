# asc_get_l0c2gm_unitflag

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:35:15.198Z pushedAt=2026-12-28T11:33:30.594Z nl=2 -->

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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

When quantization is performed along with data movement, call this API to obtain the unit_flag setting.

This state is configured by [asc_set_l0c_copy_config](asc_set_l0c_copy_config.md). For the meaning of its `is_clean_unit_flag` parameter and the configuration override behavior, see the corresponding API. For how UnitFlag works with compute and move-out instructions, see [UnitFlag Feature Description](../../cube_compute/mmad_compute_key_features/UnitFlag.md).

## Prototype

```cpp
__aicore__ inline uint64_t asc_get_l0c2gm_unitflag()
```

## Parameters

None

## Return Value

unit_flag setting. unit_flag enables fine-grained parallelism between matrix compute instructions and matrix move instructions. When this feature is enabled, the hardware moves out the computation result each time a fractal is computed. This feature does not apply to L0C Buffer accumulation scenarios.

## Pipeline Type

PIPE_S

## Constraints

None

## Examples

```cpp
uint64_t unitflag_value = asc_get_l0c2gm_unitflag();
```
