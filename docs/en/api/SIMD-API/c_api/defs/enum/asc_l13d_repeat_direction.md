# asc_l13d_repeat_direction

<!-- md-trans-meta sourceCommit=54f1d966cfcc22290ddc2c6312bbe4c6ac2a9232 translatedAt=2026-11-16T12:09:37.933Z pushedAt=2026-11-18T08:15:34.389Z nl=2 -->

`asc_l13d_repeat_direction` is used to represent the repeat iteration direction of 3D img2col data movement, and serves as the `repeat_direction` parameter type of the [asc_set_l13d_rpt](../../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt.md) and [asc_set_l13d_rpt_b](../../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt_b.md) interfaces.

The header file path is: `"c_api/defs/enum.h"`.

## Specific Definition of the Enum Class

```cpp
enum class asc_l13d_repeat_direction : uint8_t {
    M_DIRECTION = 0,
    K_DIRECTION = 1
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum value | Value | Repeat iteration direction | `repeat_stride` unit |
| --- | --- | --- | --- |
| M_DIRECTION | 0 | Iterates along the height (M) direction. | 16 elements. |
| K_DIRECTION | 1 | Iterates along the width (K) direction. | `32 / sizeof(data_type)` elements, where `data_type` is the data type of the source operand of the 3D transfer interface. |
