# asc_get_program_counter

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:19:51.556Z pushedAt=2026-12-28T11:33:30.994Z nl=2 -->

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

Obtains the pointer to the program counter, which records the current program execution position. It is commonly used to locate the current execution position during debugging, and can also be used together with APIs such as [asc_icache_preload](../../cache_ctrl/asc_icache_preload.md) to use the current instruction address as the start address for prefetching.

## Prototype

```c
__aicore__ inline int64_t asc_get_program_counter()
```

## Parameters

None

## Return Value

Returns the program counter pointer of the int64_t type.

## Pipeline Type

PIPE_S

## Constraints

This API returns a 64-bit program counter value, where bits 0 to 47 are the valid address bits and the upper 16 bits are invalid. As shown in the following code snippet, when using the value, clear the invalid upper bits with the mask `0xFFFFFFFFFFFF` (all lower 48 bits set to 1) to obtain the valid 48-bit address of the current instruction in GM.

```cpp
int64_t prefetch_length = 6;
// Obtain the current program counter (PC) value through asc_get_program_counter.
// The PC is a 64-bit return value, where bits 0 to 47 are the valid address bits. Clear the invalid upper bits with the mask 0xFFFFFFFFFFFF (all lower 48 bits set to 1),
// to obtain the valid 48-bit address of the current instruction in GM as the start address for preloading.
int64_t pc = asc_get_program_counter() & 0xFFFFFFFFFFFF;
asc_icache_preload(reinterpret_cast<void *>(pc), prefetch_length);
```

## Examples

After obtaining the PC, you can use it as the start address for instruction preloading. For the complete preloading call method, see [asc_icache_preload Examples](../../cache_ctrl/asc_icache_preload.md#examples).
