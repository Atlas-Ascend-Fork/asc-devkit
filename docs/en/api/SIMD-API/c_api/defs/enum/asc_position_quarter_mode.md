# asc_position_quarter_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:55:38.600Z pushedAt=2026-12-28T11:33:30.624Z nl=2 -->

`asc_position_quarter_mode` indicates the quarter position of the source or destination operand, and is used by the Reg type conversion API to select the data position. The corresponding `ASC_DISPERSE_*_QUARTER` constants can be directly used as API parameters.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Class Definition

```cpp
enum class asc_position_quarter_mode {
    DISPERSE_FIRST_QUARTER = 0,
    DISPERSE_SECOND_QUARTER,
    DISPERSE_THIRD_QUARTER,
    DISPERSE_FOURTH_QUARTER
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Value | Description | Corresponding Constant |
| --- | --- | --- | --- |
| DISPERSE_FIRST_QUARTER | 0 | Selects the first quarter position. | ASC_DISPERSE_FIRST_QUARTER |
| DISPERSE_SECOND_QUARTER | 1 | Selects the second quarter position. | ASC_DISPERSE_SECOND_QUARTER |
| DISPERSE_THIRD_QUARTER | 2 | Selects the third quarter position. | ASC_DISPERSE_THIRD_QUARTER |
| DISPERSE_FOURTH_QUARTER | 3 | Selects the fourth quarter position. | ASC_DISPERSE_FOURTH_QUARTER |
