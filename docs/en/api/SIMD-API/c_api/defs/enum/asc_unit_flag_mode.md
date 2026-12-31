# asc_unit_flag_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:56:22.039Z pushedAt=2026-12-28T11:33:30.628Z nl=2 -->

`asc_unit_flag_mode` configures the UnitFlag behavior after a matrix computation or matrix move-out API is executed, and serves as the type of the `unit_flag_mode` parameter in related APIs.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_unit_flag_mode : uint8_t {
    DISABLE = 0,
    ENABLE_KEEP = 2,
    ENABLE_UPDATE = 3
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Value | Description |
| --- | --- | --- |
| DISABLE | 0 | Disables UnitFlag. |
| ENABLE_KEEP | 2 | Enables UnitFlag. The hardware does not change the unit flag after executing the instruction. |
| ENABLE_UPDATE | 3 | Enables UnitFlag. The hardware changes the unit flag after executing the instruction. |
