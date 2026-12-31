# asc_position_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:55:42.244Z pushedAt=2026-12-28T11:33:30.625Z nl=2 -->

`asc_position_mode` indicates the even or odd position of a source or destination operand in a register, and is used by Reg type conversion and fused computation APIs to select the data position. The constants `ASC_POSITION_EVEN` and `ASC_POSITION_ODD` can be directly used as the position parameter of the corresponding API.

The header file path is `"c_api/defs/enum.h"`.

## Enum Class Definition

```cpp
enum class asc_position_mode {
    EVEN = 0,
    ODD
};

constexpr std::integral_constant<asc_position_mode, asc_position_mode::EVEN> ASC_POSITION_EVEN;
constexpr std::integral_constant<asc_position_mode, asc_position_mode::ODD> ASC_POSITION_ODD;
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Value | Description | Corresponding Constant |
| --- | --- | --- | --- |
| EVEN | 0 | Selects the even position. | ASC_POSITION_EVEN |
| ODD | 1 | Selects the odd position. | ASC_POSITION_ODD |
