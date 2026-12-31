# asc_l13d_repeat_direction

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:54:50.244Z pushedAt=2026-12-28T11:33:30.621Z nl=2 -->

`asc_l13d_repeat_direction` indicates the repeat iteration direction of 3D img2col carry, and serves as the `repeat_direction` parameter type of the [asc_set_l13d_rpt](../../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt.md) and [asc_set_l13d_rpt_b](../../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt_b.md) APIs.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_l13d_repeat_direction : uint8_t {
    M_DIRECTION = 0,
    K_DIRECTION = 1
};
```

## Enum Value Description

**Table 1** Enum value description

| Enum Value | Value | Repeat Iteration Direction | Unit of `repeat_stride` |
| --- | --- | --- | --- |
| M_DIRECTION | 0 | Iterates along the height (M) direction. | 16 elements. |
| K_DIRECTION | 1 | Iterates along the width (K) direction. | `32 / sizeof(data_type)` elements, where `data_type` is the data type of the source operand of the 3D carry API. |
