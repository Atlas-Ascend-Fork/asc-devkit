# asc_mutex_execute_mode

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:55:12.933Z pushedAt=2026-12-28T11:33:30.623Z nl=2 -->

`asc_mutex_execute_mode` selects the blocking or non-blocking execution mode of a mutex and serves as the type of the `mode` parameter of the [asc_lock](../../sync/intra_core_sync/asc_lock.md) and [asc_unlock](../../sync/intra_core_sync/asc_unlock.md) APIs. The compatible type name `ascMutexExecuteMode` is an alias of this type.

The header file path is `"c_api/defs/enum.h"`.

## Enumeration Definition

```cpp
enum asc_mutex_execute_mode {
    ASC_LOCK_BLOCK = 0,
    ASC_LOCK_NON_BLOCK = 1
};

using ascMutexExecuteMode = asc_mutex_execute_mode;
```

## Enum Value Details

**Table 1** Enum value description

| Enum Value | Value | Description |
| --- | --- | --- |
| ASC_LOCK_BLOCK | 0 | Blocks the execution of the pipeline specified by `pipe`. This is the default mode. |
| ASC_LOCK_NON_BLOCK | 1 | Does not block the execution of the pipeline. |
