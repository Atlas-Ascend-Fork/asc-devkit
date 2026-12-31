# asc_hf32_round_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:54:35.712Z pushedAt=2026-12-28T11:33:30.620Z nl=2 -->

asc_hf32_round_mode is the rounding mode management policy for rounding FP32 to HF32 when the HF32 mode is enabled for Mmad computation. It is used when calling [asc_set_hf32_round_mode](../../cube_compute/mmad_compute_aux_config/asc_set_hf32_round_mode.md).

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_hf32_round_mode : uint8_t {
    NEAREST_AWAY = 0,
    NEAREST_EVEN = 1,
    NEAREST_ZERO = NEAREST_AWAY  // Compatible with the old name; the actual behavior is equivalent to NEAREST_AWAY.
};
```

## Enum Value Details

| Enum Value | HF32 Rounding Mode Management Policy |
|------|-----------|
| NEAREST_AWAY | FP32 is rounded to HF32 by rounding to the nearest value, with ties rounding away from zero. |
| NEAREST_EVEN | FP32 is rounded to HF32 by rounding to the nearest value, with ties rounding to even. |
| NEAREST_ZERO | Reserved for compatibility with earlier implementations. Not recommended for use. Its actual behavior is equivalent to `NEAREST_AWAY`. |
