# asc_load3d_v2_config

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:58:36.608Z pushedAt=2026-12-28T11:33:30.634Z nl=2 -->

The header file path is `"c_api/defs/union.h"`.

asc_load3d_v2_config is used to set the repeat parameter of the Load3Dv2 API.

## Structure Definition

```cpp
constexpr uint64_t ASC_DEFAULT_LOAD3D_V2_CONFIG_VALUE = 0x0000000000010000;
union asc_load3d_v2_config {
    uint64_t config = ASC_DEFAULT_LOAD3D_V2_CONFIG_VALUE;
    struct {
        uint64_t rpt_stride : 16;
        uint64_t rpt_time : 8;
        uint64_t rpt_mode : 1;
        uint64_t reserved2 : 39;
    };
};
```

## Field Description

**Table 1** Field description

|Field|Description|
|----------|----------|
| rpt_stride | Distance between the start addresses of the previous iteration and the next iteration in the height/width direction. Value range: [0, 65535]. Default value: 0. |
| rpt_time | Number of iterations in the height/width direction. Value range: [0, 255]. Default value: 1. |
| rpt_mode | Controls the direction of repeat iteration. Value range: [0, 1]. Default value: 0.<br>0: Iteration along the height direction.<br>1: Iteration along the width direction. |
