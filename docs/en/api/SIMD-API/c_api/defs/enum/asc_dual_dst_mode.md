# asc_dual_dst_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:54:21.991Z pushedAt=2026-12-28T11:33:30.619Z nl=2 -->

`asc_dual_dst_mode` indicates the dual-target split mode used when data is moved out of the L0C Buffer, and serves as the type of the `dual_dst_ctrl` parameter in the matrix move-out API.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum class asc_dual_dst_mode : uint8_t {
    DUAL_DST_DISABLE = 0,
    DUAL_DST_SPLIT_M = 1,
    DUAL_DST_SPLIT_N = 2
};
```

## Enum Value Description

**Table 1** Enum value description

| Enum Value | Value | Description |
| --- | --- | --- |
| DUAL_DST_DISABLE | 0 | Disables the dual-target mode. |
| DUAL_DST_SPLIT_M | 1 | Enables the dual-target mode and splits data along the M direction. |
| DUAL_DST_SPLIT_N | 2 | Enables the dual-target mode and splits data along the N direction. |
