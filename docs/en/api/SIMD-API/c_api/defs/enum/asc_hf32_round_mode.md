# asc_hf32_round_mode

<!-- md-trans-meta sourceCommit=54f1d966cfcc22290ddc2c6312bbe4c6ac2a9232 translatedAt=2026-11-16T12:09:26.086Z pushedAt=2026-11-18T08:15:34.388Z nl=2 -->

asc_hf32_round_mode is used to manage the rounding mode policy for rounding from FP32 to HF32 when the HF32 mode is enabled for Mmad computation. It is used when calling [asc_set_hf32_round_mode](../../cube_compute/mmad_compute_aux_config/asc_set_hf32_round_mode.md).

The header file path is: `"c_api/defs/enum.h"`.

## Specific Definition of the Enum Class

```cpp
enum class asc_hf32_round_mode : uint8_t {
    NEAREST_AWAY = 0,
    NEAREST_EVEN = 1,
    NEAREST_ZERO = NEAREST_AWAY  // Compatible with the old name; the actual behavior is equivalent to NEAREST_AWAY.
};
```

## Enum Value Details

|Enum Value|HF32 Rounding Mode Management Policy|
|------|-----------|
| NEAREST_AWAY | FP32 is rounded to HF32 by rounding to the nearest value, with ties away from zero. |
| NEAREST_EVEN | FP32 is rounded to HF32 by rounding to the nearest value, with ties to even. |
| NEAREST_ZERO | Used for compatibility with the old implementation and not recommended. The actual behavior is equivalent to `NEAREST_AWAY`. |
