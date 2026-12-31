# asc_channel_pad_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:54:38.899Z pushedAt=2026-12-28T11:33:30.621Z nl=2 -->

The header file path is `"c_api/defs/enum.h"`.

asc_channel_pad_mode is used to represent the padding or compression mode of each 32-byte channel block when data is moved from GM to the L1 buffer. It can be used with the [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md) high-dimensional split data movement API. This mode is a typed definition of the hardware `pad_func_mode`, applies to each 32-byte channel data block, and has a value range of [0, 8].

`EXPAND_*` is a padding mode that inserts padding values into the destination data. The channel padding value is set via [asc_set_gm2l1_padding](../../cube_datamove/cube_load_aux_config/asc_set_gm2l1_padding.md).

`COMPACT_*` is a deletion mode that removes the high-order portion of data from each 32-byte source data block, keeping only the low-order valid region.

This enumeration controls the padding or deletion within a channel block, which differs from the left and right padding configured via [asc_set_gm2l1_pad](../../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md).

## Enum Class Definition

```cpp
enum class asc_channel_pad_mode : uint8_t {
    NONE = 0,
    EXPAND_1B = 1,
    EXPAND_2B = 2,
    EXPAND_4B = 3,
    EXPAND_8B = 4,
    EXPAND_16B = 5,
    COMPACT_4B = 6,
    COMPACT_8B = 7,
    COMPACT_16B = 8
};
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Value | Description |
| --- | --- | --- |
| NONE | 0 | No channel padding or compression is performed. |
| EXPAND_1B | 1 | Inserts 31 bytes of padding value after each 1 byte of source data, where each inserted padding has a bit width of b8. |
| EXPAND_2B | 2 | Inserts 15 padding values after each 2 bytes of source data, where each inserted padding has a bit width of b16. |
| EXPAND_4B | 3 | Inserts 14 padding values after each 4 bytes of source data, where each inserted padding has a bit width of b16. |
| EXPAND_8B | 4 | Inserts 12 padding values after each 8 bytes of source data, where each inserted padding has a bit width of b16. |
| EXPAND_16B | 5 | Inserts 8 padding values after each 16 bytes of source data, where each inserted padding has a bit width of b16. |
| COMPACT_4B | 6 | For each 32 bytes of source data, reserves the low 4 bytes and discards the high 28 bytes, keeping only the 4 least significant bytes. |
| COMPACT_8B | 7 | For each 32 bytes of source data, reserves the low 8 bytes and discards the high 24 bytes, keeping only the 8 least significant bytes. |
| COMPACT_16B | 8 | For each 32 bytes of source data, reserves the low 16 bytes and discards the high 16 bytes, keeping only the 16 least significant bytes. |
