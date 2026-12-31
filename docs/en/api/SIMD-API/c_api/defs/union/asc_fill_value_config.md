# asc_fill_value_config

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:58:07.043Z pushedAt=2026-12-28T11:33:30.632Z nl=2 -->

The header file path is `"c_api/defs/union.h"`.

asc_fill_value_config is the initialization parameter structure for fill_value. It contains the initialization parameters that need to be configured for the [asc_fill_l0a](../../cube_datamove/cube_load_aux_config/asc_fill_l0a.md)/[asc_fill_l0b](../../cube_datamove/cube_load_aux_config/asc_fill_l0b.md)/[asc_fill_l1](../../cube_datamove/cube_load_aux_config/asc_fill_l1.md) APIs.

## Structure Definition

```cpp
constexpr uint64_t ASC_FILL_VALUE_DEFAULT_VALUE = 0x0000000000000000;
union asc_fill_value_config {
    uint64_t config = ASC_FILL_VALUE_DEFAULT_VALUE;
    struct {
        uint64_t repeat : 15;
        uint64_t reserved1 : 1;
        uint64_t blk_num : 15;
        uint64_t reserved2 : 1;
        uint64_t dst_gap : 15;
        uint64_t reserved3 : 17;
    };
};
```

## Field Description

**Table 1** Field description

|Field|Description|
|----------|----------|
| repeat | Number of iterations. Default value: 0. Value range: [0, 32767]. |
| blk_num | Number of data blocks initialized per iteration. Default value: 0. Value range: [0, 32767].<br>When the destination operand is in the L1 Buffer, the data block size is 32B. When the destination operand is in the L0A Buffer/L0B Buffer, the data block size is 512B. |
| dst_gap | Distance between the end address of the previous iteration and the start address of the next iteration of the destination operand. Default value: 0. Value range: [0, 32767].<br>When the destination operand is in the L1 Buffer, the unit is 32B. When the destination operand is in the L0A Buffer/L0B Buffer, the unit is 512B. |
