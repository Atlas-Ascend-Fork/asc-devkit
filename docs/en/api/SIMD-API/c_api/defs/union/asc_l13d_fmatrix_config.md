# asc_l13d_fmatrix_config

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:58:14.602Z pushedAt=2026-12-28T11:33:30.633Z nl=2 -->

The header file path is `"c_api/defs/union.h"`.

asc_l13d_fmatrix_config is used to set the Feature map attribute parameters of the 3D format data movement API of [asc_copy_l12l0a](../../cube_datamove/cube_compute_load/asc_copy_l12l0a.md)/[asc_copy_l12l0b](../../cube_datamove/cube_compute_load/asc_copy_l12l0b.md).

## Structure Definition

```cpp
constexpr uint64_t ASC_DEFAULT_L13D_FMATRIX_CONFIG_VALUE = 0;
union asc_l13d_fmatrix_config {
    uint64_t config = ASC_DEFAULT_L13D_FMATRIX_CONFIG_VALUE;
    struct {
        uint16_t l1_width;
        uint16_t l1_height;
        uint8_t padding_left_size;
        uint8_t padding_right_size;
        uint8_t padding_top_size;
        uint8_t padding_bottom_size;
    };
};
```

## Constraints

After a union variable of the `asc_l13d_fmatrix_config` type is defined, `l1_height` and `l1_width` must be assigned values that meet the actual scenario and value range requirements.

## Field Description

**Table 1** Field description

|Field|Description|
|----------|----------|
| l1_width | Width of the Feature map. Value range: [1, 32767]. |
| l1_height | Height of the Feature map. Value range: [1, 32767]. |
| padding_left_size | Size of the left padding. Value range: [0, 255]. |
| padding_right_size | Size of the right padding. Value range: [0, 255]. |
| padding_top_size | Size of the top padding. Value range: [0, 255]. |
| padding_bottom_size | Size of the bottom padding. Value range: [0, 255]. |
