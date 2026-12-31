# cast_round_mode

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:20:03.096Z pushedAt=2026-12-28T11:35:00.978Z nl=2 -->

## Description

Header file path: `"tensor_api/experimental/arch/vector/defs/reg_enum.h"`.

`cast_round_mode` specifies the rounding mode for [cast](../register_convert/cast.md) conversion.

## Type Definition

```cpp
enum class cast_round_mode {
    unknown = -1,
    rint,
    round,
    floor,
    ceil,
    trunc,
    odd,
    hybrid,
};
```

## Enum Value Description

| Enum Value | Description |
| :-- | :-- |
| unknown | No rounding mode specified. Reserved value. |
| rint | Round to the nearest value, with ties rounding to even. |
| round | Round to the nearest value, with ties rounding away from 0. |
| floor | Round toward negative infinity. |
| ceil | Round toward positive infinity. |
| trunc | Round toward 0. |
| odd | Round to the nearest odd value. Currently supported only for `float` to `half` conversion. |
| hybrid | Hybrid rounding. Currently used for `float` or `half` to `hifloat8_t` conversion. |

For the specific behavior of rounding modes and the supported type combinations, see [Rounding Modes and Saturation Modes](../register_convert/rounding_mode.md) and [Data Type Description of cast](../register_convert/cast.md#data-type).
