# asc_get_block_idx (Deprecated)

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:10:07.300Z pushedAt=2026-12-29T08:12:46.139Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/utils/sys_var.h"`.

**This API is deprecated. Use the [built-in variable block_idx](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#built-in-variables) in combination with the [asc_get_sub_block_num](../utils/sys_var/asc_get_sub_block_num.md) and [asc_get_sub_block_id](../utils/sys_var/asc_get_sub_block_id.md) APIs as a replacement.**

Obtains the index of the current running core (logical core). For the replacement, the index is computed based on the logical position:

```cpp
int64_t blockIdx = block_idx * asc_get_sub_block_num() + asc_get_sub_block_id();  // Replacement for asc_get_block_idx().
__gm__ float* xGm = x + blockIdx * blockLength;
```

### Migration Description

- In non-Mix scenarios, the built-in variable `block_idx` can be used directly, and its value equals the return value of `asc_get_block_idx()`.
- In Mix scenarios (where the `__mix__` function is used to execute the space qualifier), the built-in variable `block_idx` only identifies the position of the current combination in the entire grid. The logical core index must be computed in combination with the sub-block information: `logic_idx = block_idx * sub_block_num + sub_block_idx`, that is, `block_idx * asc_get_sub_block_num() + asc_get_sub_block_id()`. The value of this expression is the same as the return value of the original API.
- Before use, refer to the [built-in variable description](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#built-in-variables) to confirm the applicable scenarios.

## Prototype

```cpp
__aicore__ inline int64_t asc_get_block_idx()
```

## Parameters

None

## Return Value

Index of the current running core.

## Pipeline Type

`PIPE_S`

## Constraints

None

## Examples

```cpp
int64_t blockIdx = block_idx * asc_get_sub_block_num() + asc_get_sub_block_id();  // Obtain the index of the current running core; replacement for asc_get_block_idx().
```
