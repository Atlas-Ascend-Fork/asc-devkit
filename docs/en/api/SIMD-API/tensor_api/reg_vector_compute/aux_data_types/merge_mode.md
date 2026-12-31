# merge_mode

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:21:01.598Z pushedAt=2026-12-28T11:35:00.979Z nl=2 -->

## Description

Header file path: `"tensor_api/experimental/arch/vector/defs/reg_enum.h"`.

`merge_mode` specifies how elements in the destination register that are not selected by the mask are handled in a register write operation with a mask.

## Type Definition

```cpp
enum class merge_mode {
    zeroing,
    merging,
};
```

## Enum Value Description

| Enum Value | Description |
| :-- | :-- |
| zeroing | Elements not selected by the mask are set to 0 in the destination register. |
| merging | Elements not selected by the mask retain their original values in the destination register. |

## Usage

`merge_mode` is used as a template parameter. Using the [fill](../register_broadcast/fill.md) API as an example, `merge_mode::zeroing` is used by default. To retain the elements in the destination register that are not selected by the mask, specify `merge_mode::merging` as follows:

```cpp
dst = asc::te::experimental::fill<asc::te::experimental::merge_mode::merging>(dst, value, mask);
```

Using the `fill` API as an example, the zeroing and merging modes are illustrated as follows:

**Figure 1** zeroing/merging comparison<a id="fig1"></a>

![](../../../../figures/zeroing_merging_comparison.png "zeroing/merging comparison")
