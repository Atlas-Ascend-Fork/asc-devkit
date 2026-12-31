# asc_saturation_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:56:10.075Z pushedAt=2026-12-28T11:33:30.627Z nl=2 -->

asc_saturation_mode indicates the mode type on which saturation control acts. It is used when calling [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) and [asc_get_saturation_flag](../../spr/asc_get_saturation_flag.md).

The header file path is `"c_api/defs/enum.h"`.

## Enum Class Definition

```cpp
enum class asc_saturation_mode : uint8_t {
    FLOAT = 48,
    FLOAT8 = 50,
    INT = 53,
    CAST = 59
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Description |
| ------ | ----------- |
| FLOAT | Saturation control for floating-point computation and some floating-point precision conversion scenarios. Floating-point computation supports the half data type; floating-point precision conversion supports the hifloat8_t, fp8_e8m0_t, fp8_e5m2_t, fp8_e4m3fn_t, half, and bfloat16_t data types. |
| FLOAT8 | Saturation control for scenarios related to fp8_e8m0_t, fp8_e5m2_t, and fp8_e4m3fn_t. |
| INT | Saturation/truncation control for integer computation overflow. |
| CAST | Precision conversion saturation control for floating-point-to-integer or integer-to-integer conversion. It takes effect only when the saturation policy is [asc_override_strategy::USE_GLOBAL](asc_override_strategy.md). |

For the behavioral differences of enabling/disabling saturation in each mode, see the description of the `enable_sat` parameter in [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md).
