# cast_sat_mode

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:20:28.971Z pushedAt=2026-12-28T11:35:00.979Z nl=2 -->

## Description

Header file path: `"tensor_api/experimental/arch/vector/defs/reg_enum.h"`.

`cast_sat_mode` specifies whether to use saturation mode during [cast](../register_convert/cast.md) conversion.

## Type Definition

```cpp
enum class cast_sat_mode {
    unknown = -1,
    not_sat,
    sat,
};
```

## Enum Value Description

| Enum Value | Description |
| :-- | :-- |
| unknown | Reserved value used when the conversion type does not support saturation mode configuration. |
| not_sat | Non-saturation mode. When the value is out of range, it is truncated to the destination format, or special values supported by the floating-point format are retained. |
| sat | Saturation mode. When the value is out of range, the result is clamped to the boundary of the destination type. |

For the specific behavior of different type conversions, see [Rounding Mode and Saturation Mode](../register_convert/rounding_mode.md) and [Saturation and Non-saturation Modes of cast](../register_convert/cast.md#saturation-and-non-saturation-modes).
